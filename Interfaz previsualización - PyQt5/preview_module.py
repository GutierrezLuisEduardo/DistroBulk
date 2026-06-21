"""
preview_module.py
=================
Módulo de previsualización del intérprete DistroBulk.

Recibe por stdin un payload JSON construido por PreviewBridge (C++) con la
siguiente estructura:

{
  "global":     "ffmpeg",
  "inputs":     "-i \"path1\" -i \"path2\"",
  "precedence": "[predA_proc_v][predA_proc_a]",
  "preview":    "-c:v libx264 ... | ffplay ...",
  "apply":      ["op1", "op2", ...],
  "stream": {
    "id":         "...",
    "type":       "Multimedia|Etapa|Segmento|Disposal|Mask",
    "i":          "...",
    "f":          "...",
    "entrance":   "...",
    "walkout":    "...",
    "apply":      [...],
    "precedence": [...],
    "origin_paths": [...],
    "chain_base": "...",
    "filetype":   "...",      // Multimedia
    "path":       "...",      // Multimedia
    "index":      N,          // Multimedia
    "subject_id": "...",      // Etapa / Segmento
    "contenido":  [...],      // Segmento
    "inputs":     [...],      // Disposal / Mask
    "master_clip": "...",     // Disposal / Mask
    "keep_audio": [...],      // Disposal / Mask
    "masksrc_id": "..."       // Mask
  },
  "presets": {
    "specs": [
      { "id": "...", "type": "...", "mappings": [...], "OVS": { ... } },
      ...
    ]
  }
}

Flujo:
  1. Lee el payload de stdin.
  2. Construye la chain base a partir de chain_base del Stream.
  3. Para cada operación en `apply`:
       a. Consulta el catálogo de operaciones (operaciones.json).
       b. Resuelve la operación (union, link, reference, discard, o ffmpeg nativa).
       c. Abre la interfaz PyQt5 para esa operación.
       d. Acumula la cadena de parámetros configurada por el usuario.
  4. Por cada Spec en presets:
       a. Sustituye los símbolos $KEY$ en la chain con los valores de OVS del Spec.
       b. Ensambla el comando de previsualización completo.
       c. Lanza ffplay a través de os.system().
  5. Retorna por stdout la chain SIN símbolos sustituidos (chain base enriquecida
     con los parámetros elegidos por el usuario).

Restricciones (de la documentación):
  - ffplay con ultrafast, 20fps, bajo muestreo de audio.
  - La chain retornada debe conservar los símbolos $KEY$ sin sustituir.
  - Interfaz PyQt5 dinámica basada en el catálogo JSON.
"""

import sys
import json
import os
import re

from PyQt5.QtWidgets import (
    QApplication, QDialog, QLabel, QVBoxLayout, QHBoxLayout,
    QSlider, QLineEdit, QPushButton, QComboBox, QTextEdit,
    QFileDialog, QMessageBox, QScrollArea, QWidget,
)
from PyQt5.QtCore import Qt


# ═══════════════════════════════════════════════════════════════════════════
#  Constantes
# ═══════════════════════════════════════════════════════════════════════════

DEFAULT_CATALOG_PATH = os.path.join(os.path.dirname(__file__), "operaciones.json")


# ═══════════════════════════════════════════════════════════════════════════
#  Carga de catálogo
# ═══════════════════════════════════════════════════════════════════════════

def cargar_catalogo(path: str = DEFAULT_CATALOG_PATH) -> dict:
    """Carga el catálogo JSON de operaciones."""
    with open(path, "r", encoding="utf-8") as f:
        return json.load(f)


# ═══════════════════════════════════════════════════════════════════════════
#  Resolución de tipos de comando del catálogo
# ═══════════════════════════════════════════════════════════════════════════

def tipo_comando(config: dict) -> str:
    """Retorna el tipo de comando: 'union', 'link', 'reference', 'discard', 'ffmpeg'."""
    return config.get("DB_type", "ffmpeg")


def resolver_operacion(nombre: str, catalogo: dict) -> list[tuple[str, dict]]:
    """
    Dado el nombre de una operación del catálogo, retorna una lista de
    tuplas (nombre_ffmpeg, config_interfaz) listas para mostrarse en GUI.

    Tipos soportados:
      - ffmpeg:    un único comando nativo.
      - union:     varios comandos mostrados secuencialmente.
      - link:      varios comandos con parámetros enlazados.
      - reference: alias de otro comando.
      - discard:   comando con opciones removidas.
    """
    if nombre not in catalogo:
        # Operación nativa de FFMPEG no declarada en catálogo:
        # tratarla como comando predefinido sin parámetros.
        return [(nombre, {"__predefinido__": True})]

    config = catalogo[nombre]
    tc = tipo_comando(config)

    if tc == "ffmpeg":
        return [(nombre, config)]

    elif tc == "union":
        comandos = config.get("commands", [])
        resultado = []
        for cmd in comandos:
            resultado.extend(resolver_operacion(cmd, catalogo))
        return resultado

    elif tc == "link":
        comandos = config.get("commands", [])
        mappings = config.get("mappings", [])
        resultado = []
        for cmd in comandos:
            resultado.extend(resolver_operacion(cmd, catalogo))
        # El módulo de interfaz aplica los links visualmente; aquí sólo
        # propagamos la lista de comandos con la metadata de link adjunta.
        for i, (n, c) in enumerate(resultado):
            c["__link_mappings__"] = mappings
            c["__link_index__"] = i
            c["__link_commands__"] = comandos
        return resultado

    elif tc == "reference":
        cmd_ref = config.get("command", nombre)
        return resolver_operacion(cmd_ref, catalogo)

    elif tc == "discard":
        cmd_ref = config.get("command", nombre)
        opciones_descartar = set(config.get("options", []))
        base = resolver_operacion(cmd_ref, catalogo)
        resultado = []
        for n, c in base:
            c_filtrado = {
                k: v for k, v in c.items()
                if k.split("{")[0] not in opciones_descartar
                   or k.startswith("__")
            }
            resultado.append((n, c_filtrado))
        return resultado

    else:
        return [(nombre, config)]


# ═══════════════════════════════════════════════════════════════════════════
#  Sustitución de símbolos $KEY$
# ═══════════════════════════════════════════════════════════════════════════

def sustituir_simbolos(cadena: str, ovs: dict) -> str:
    """Sustituye todos los tokens $KEY$ presentes en `cadena` con los valores de `ovs`."""
    def reemplazar(m):
        key = m.group(1)
        return ovs.get(key, m.group(0))
    return re.sub(r'\$([A-Z_]+)\$', reemplazar, cadena)


# ═══════════════════════════════════════════════════════════════════════════
#  Ensamblado de comando de previsualización
# ═══════════════════════════════════════════════════════════════════════════

def ensamblar_comando_preview(
    global_str: str,
    inputs: str,
    chain_sustituida: str,
    stream_id: str,
    stream_type: str,
    precedence: str,
    preview_suffix: str,
) -> str:
    """
    Construye el comando ffmpeg completo para previsualización.

    Estructura:
      ffmpeg [global] [inputs] -filter_complex "[precedence][chain][id_proc_v]" \
        -map "[id_proc_v]" -map "[id_proc_a]" [preview_suffix]

    Para Multimedia, el label de entrada ya está embebido en chain_sustituida
    (e.g. "[0:v]..."). Para los demás tipos, la precedencia se antepone.
    """
    label_v = f"[{stream_id}_proc_v]"
    label_a = f"[{stream_id}_proc_a]"

    # La chain ya debe contener los labels de salida correctos generados
    # por ChainBuilder. Nos limitamos a ensamblarla con ffplay.
    fc = f'"{chain_sustituida}"'

    cmd = (
        f"{global_str} -loglevel warning "
        f"{inputs} "
        f"-filter_complex {fc} "
        f'-map "{label_v}" -map "{label_a}" '
        f"{preview_suffix}"
    )
    return cmd


# ═══════════════════════════════════════════════════════════════════════════
#  Interfaz PyQt5 — Ventana de operación
# ═══════════════════════════════════════════════════════════════════════════

class VentanaOperacion(QDialog):
    """
    Ventana modal que muestra los controles de una operación FFMPEG.
    Al aceptar, expone `self.cadena_resultado` con la cadena de parámetros
    en formato FFmpeg: "op=param1=val1:param2=val2" o "null" si sin cambios.
    """

    def __init__(
        self,
        nombre_op: str,
        config: dict,
        stream_id: str,
        stream_type: str,
        op_index: int,
        total_ops: int,
        parent=None,
    ):
        super().__init__(parent)
        self.nombre_op = nombre_op
        self.config = config
        self.stream_id = stream_id
        self._temp = {}          # opción → "opción=valor"
        self.cadena_resultado = None

        self.setWindowTitle(f"[{stream_id}] {nombre_op}  ({op_index}/{total_ops})")
        self.setMinimumWidth(520)
        self.setModal(True)

        # Layout raíz con área de scroll
        raiz = QVBoxLayout(self)

        # Título
        titulo = QLabel(
            f'<b>Stream:</b> <tt>{stream_id}</tt> ({stream_type})<br>'
            f'<b>Operación:</b> <tt>{nombre_op}</tt>  '
            f'[{op_index} / {total_ops}]'
        )
        titulo.setWordWrap(True)
        raiz.addWidget(titulo)

        # Área scrollable
        scroll = QScrollArea()
        scroll.setWidgetResizable(True)
        contenedor = QWidget()
        self._ly = QVBoxLayout(contenedor)
        scroll.setWidget(contenedor)
        raiz.addWidget(scroll)

        # Construir controles
        if config.get("__predefinido__"):
            self._ly.addWidget(QLabel("Comando predefinido. Sin parámetros adicionales."))
        else:
            self._construir_controles()

        # Botones
        btn_row = QHBoxLayout()
        self._btn_preview = QPushButton("Vista previa")
        self._btn_siguiente = QPushButton("Siguiente →")
        self._btn_preview.clicked.connect(self._vista_previa_temp)
        self._btn_siguiente.clicked.connect(self._aceptar)
        btn_row.addWidget(self._btn_preview)
        btn_row.addStretch()
        btn_row.addWidget(self._btn_siguiente)
        raiz.addLayout(btn_row)

        # Callback de previsualización (se inyecta desde fuera)
        self._preview_callback = None

    # ── Construcción de controles ──────────────────────────────────────────

    def _construir_controles(self):
        for clave, valores in self.config.items():
            if clave.startswith("__"):
                continue

            # Separar nombre y tipo de la clave: "nombre{tipo}"
            m = re.match(r'^([^{]+)\{([^}]+)\}$', clave)
            if not m:
                continue
            nombre, tipo = m.group(1), m.group(2)

            etiqueta = QLabel(nombre.replace("_", " ").title() + ":")
            etiqueta.setStyleSheet("margin-top: 6px;")
            self._ly.addWidget(etiqueta)

            if tipo == "r":
                self._crear_rango(nombre, valores)
            elif tipo == "l":
                self._crear_lista(nombre, valores)
            elif tipo == "p":
                self._crear_path(nombre, valores)
            elif tipo == "d":
                self._crear_predefinido(nombre, valores)
            elif tipo in ("t", "to"):
                self._crear_texto(nombre, valores, tipo)
            else:
                self._ly.addWidget(QLabel(f"[tipo '{tipo}' no soportado]"))

    def _crear_rango(self, nombre: str, valores: list):
        """Slider + caja de texto para parámetros numéricos."""
        try:
            vmin, vmax, vdef, vstep = map(float, valores[:4])
        except (ValueError, TypeError):
            self._ly.addWidget(QLabel(f"[rango inválido para {nombre}]"))
            return

        coef = 1000 if vstep < 1 else 1
        slider = QSlider(Qt.Horizontal)
        slider.setRange(int(vmin * coef), int(vmax * coef))
        slider.setValue(int(vdef * coef))
        slider.setSingleStep(max(1, int(vstep * coef)))

        caja = QLineEdit(f"{vdef:.3f}")
        caja.setFixedWidth(90)
        caja.setAlignment(Qt.AlignRight)

        fila = QHBoxLayout()
        fila.addWidget(slider)
        fila.addWidget(caja)
        self._ly.addLayout(fila)

        setattr(self, f"_slider_{nombre}", slider)
        setattr(self, f"_caja_{nombre}", caja)

        # Inicializar temp
        self._temp[nombre] = f"{nombre}={vdef:.3f}"

        def _desde_slider(v, _n=nombre, _c=coef):
            real = round(v / _c, 3)
            getattr(self, f"_caja_{_n}").setText(f"{real:.3f}")
            self._temp[_n] = f"{_n}={real}"

        def _desde_caja(_n=nombre, _c=coef):
            sl = getattr(self, f"_slider_{_n}")
            cb = getattr(self, f"_caja_{_n}")
            try:
                v = float(cb.text().replace(",", "."))
                vmin_r = sl.minimum() / _c
                vmax_r = sl.maximum() / _c
                if not (vmin_r <= v <= vmax_r):
                    raise ValueError(f"Fuera de rango [{vmin_r}, {vmax_r}]")
                sl.setValue(int(round(v * _c)))
                self._temp[_n] = f"{_n}={v:.3f}"
            except ValueError as e:
                QMessageBox.warning(self, "Valor inválido", str(e))
                v_act = sl.value() / _c
                cb.setText(f"{v_act:.3f}")

        slider.valueChanged.connect(_desde_slider)
        caja.editingFinished.connect(_desde_caja)

    def _crear_lista(self, nombre: str, valores: list):
        """ComboBox para selección de una opción predefinida."""
        combo = QComboBox()
        opciones = [str(v) for v in valores]
        combo.addItems(opciones)
        if opciones:
            combo.setCurrentText(opciones[0])
            self._temp[nombre] = f"{nombre}={opciones[0]}"

        def _cambio(text, _n=nombre):
            self._temp[_n] = f"{_n}={text}"

        combo.currentTextChanged.connect(_cambio)
        setattr(self, f"_combo_{nombre}", combo)
        self._ly.addWidget(combo)

    def _crear_path(self, nombre: str, valores: list):
        """Selector de archivo."""
        try:
            desc = str(valores[0]) if len(valores) > 0 else "archivo"
            filtro = str(valores[1]) if len(valores) > 1 else "*"
            defecto = str(valores[2]) if len(valores) > 2 else ""
        except IndexError:
            desc, filtro, defecto = "archivo", "*", ""

        indicador = QLabel(f"Por defecto: {defecto}")
        boton = QPushButton("Seleccionar archivo…")

        self._temp[nombre] = f"{nombre}={defecto}"

        def _seleccionar(_n=nombre, _d=desc, _f=filtro, _ind=indicador):
            ruta, _ = QFileDialog.getOpenFileName(self, f"Seleccionar {_d}", filter=_f)
            if ruta:
                _ind.setText(f"Seleccionado: {ruta}")
                self._temp[_n] = f"{_n}={ruta}"

        boton.clicked.connect(_seleccionar)
        self._ly.addWidget(indicador)
        self._ly.addWidget(boton)

    def _crear_predefinido(self, nombre: str, valores: list):
        """Información textual de comando predefinido (sin parámetros)."""
        msg = str(valores[0]) if valores else "Comando predefinido."
        self._ly.addWidget(QLabel(f"ℹ {msg}"))
        self._temp[nombre] = nombre     # sin "=" adicional

    def _crear_texto(self, nombre: str, valores: list, tipo: str):
        """Campo de texto libre, con soporte de mutua exclusión."""
        desc = str(valores[0]) if len(valores) > 0 else nombre
        defecto_raw = valores[1] if len(valores) > 1 else None
        defecto = str(defecto_raw) if defecto_raw is not None else ""
        me_raw = valores[-1] if tipo == "to" and len(valores) > 2 else None
        excluyentes = str(me_raw).split("|") if me_raw else []

        label_desc = QLabel(desc)
        campo = QTextEdit()
        campo.setFixedHeight(72)
        boton_guardar = QPushButton("Guardar")

        if defecto:
            campo.setPlainText(defecto)
            # El valor por defecto NO se guarda hasta que el usuario pulse "Guardar"
            # (comportamiento idéntico al de la interfaz original)

        def _guardar(_n=nombre, _excl=excluyentes, _c=campo):
            txt = _c.toPlainText()
            for ex in _excl:
                self._temp.pop(ex, None)
            self._temp[_n] = f"{_n}={txt}"

        boton_guardar.clicked.connect(_guardar)
        setattr(self, f"_campo_{nombre}", campo)
        self._ly.addWidget(label_desc)
        self._ly.addWidget(campo)
        self._ly.addWidget(boton_guardar)

    # ── Acciones de botones ────────────────────────────────────────────────

    def _cadena_params_actual(self) -> str:
        """Ensambla los parámetros actuales como 'op=k1=v1:k2=v2' o 'null'."""
        if self.config.get("__predefinido__"):
            return self.nombre_op

        partes = list(self._temp.values())
        if not partes:
            return "null"
        params = ":".join(partes)
        return f"{self.nombre_op}={params}" if params else "null"

    def _vista_previa_temp(self):
        """Invoca el callback de previsualización con los parámetros actuales."""
        if self._preview_callback:
            self._preview_callback(self._cadena_params_actual())

    def _aceptar(self):
        self.cadena_resultado = self._cadena_params_actual()
        self.accept()


# ═══════════════════════════════════════════════════════════════════════════
#  Construcción de la chain con los ajustes del usuario
# ═══════════════════════════════════════════════════════════════════════════

def _insertar_op_en_chain(chain_base: str, cadena_op: str, stream_type: str) -> str:
    """
    Inserta la cadena de la operación configurada dentro del chain_base.

    El chain_base tiene la forma (ejemplo Etapa):
      "[subjectId_proc_v]null[id_proc_v];[subjectId_proc_a]null[id_proc_a]"

    Sustituimos el segmento de operación (que en chain_base era "null" o la
    operación de ChainBuilder) por la operación recién configurada.

    Estrategia simple: reemplazar la primera ocurrencia de la operación
    base original en cada sub-cadena de video/audio.  Si la op es "null"
    (predefinida), no hacemos nada.
    """
    if cadena_op in ("null", "anull"):
        return chain_base
    # La operación irá al lugar del primer filtro no-nulo. ChainBuilder
    # ya dejó la cadena correcta; el módulo sólo la enriquece con
    # parámetros del usuario, reemplazando la op sin parámetros.
    op_nombre = cadena_op.split("=")[0]
    chain_nueva = chain_base.replace(op_nombre, cadena_op, 1)
    return chain_nueva


# ═══════════════════════════════════════════════════════════════════════════
#  Módulo principal
# ═══════════════════════════════════════════════════════════════════════════

def main():
    # ── 1. Leer payload desde stdin ──────────────────────────────────────
    raw = sys.stdin.read()
    try:
        payload = json.loads(raw)
    except json.JSONDecodeError as e:
        print(f"[preview_module] ERROR: JSON inválido: {e}", file=sys.stderr)
        sys.exit(1)

    global_str   = payload.get("global", "ffmpeg")
    inputs_str   = payload.get("inputs", "")
    precedence   = payload.get("precedence", "")
    preview_sfx  = payload.get("preview", "")
    apply_ops    = payload.get("apply", ["null"])
    stream_data  = payload.get("stream", {})
    presets_data = payload.get("presets", {"specs": []})

    stream_id    = stream_data.get("id", "stream")
    stream_type  = stream_data.get("type", "Stream")
    chain_base   = stream_data.get("chain_base", "")
    specs        = presets_data.get("specs", [])

    # ── 2. Cargar catálogo ───────────────────────────────────────────────
    catalog_path = os.environ.get("DISTROB_CATALOG", DEFAULT_CATALOG_PATH)
    try:
        catalogo = cargar_catalogo(catalog_path)
    except FileNotFoundError:
        print(
            f"[preview_module] ERROR: Catálogo no encontrado en '{catalog_path}'",
            file=sys.stderr,
        )
        sys.exit(1)

    # ── 3. Inicializar PyQt5 ─────────────────────────────────────────────
    app = QApplication.instance() or QApplication(sys.argv)

    # ── 4. Chain acumulada (con símbolos $KEY$ sin sustituir) ────────────
    chain_actual = chain_base   # se irá actualizando op a op

    # Diccionario: nombre_op → cadena_configurada (sin sustitución)
    ops_configuradas: dict[str, str] = {}

    # ── 5. Iterar sobre operaciones ──────────────────────────────────────
    total_ops = len(apply_ops)
    op_global_idx = 0

    for op_nombre in apply_ops:
        # Resolver la operación en la lista de (ffmpeg_cmd, config_gui)
        sub_ops = resolver_operacion(op_nombre, catalogo)

        for ffmpeg_cmd, config_gui in sub_ops:
            op_global_idx += 1

            # ── 5a. Abrir ventana de interfaz ────────────────────────────
            ventana = VentanaOperacion(
                nombre_op=ffmpeg_cmd,
                config=config_gui,
                stream_id=stream_id,
                stream_type=stream_type,
                op_index=op_global_idx,
                total_ops=total_ops,
            )

            # ── 5b. Inyectar callback de previsualización ────────────────
            def _hacer_preview(
                cadena_op_conf: str,
                _chain=chain_actual,
                _cmd_f=ffmpeg_cmd,
            ):
                """
                Previsualiza el estado actual:
                sustituye símbolos por cada Spec y lanza ffplay.
                """
                chain_enriquecida = _insertar_op_en_chain(_chain, cadena_op_conf, stream_type)

                for spec in specs:
                    ovs = spec.get("OVS", {})
                    chain_sust = sustituir_simbolos(chain_enriquecida, ovs)

                    cmd = ensamblar_comando_preview(
                        global_str=global_str,
                        inputs=inputs_str,
                        chain_sustituida=chain_sust,
                        stream_id=stream_id,
                        stream_type=stream_type,
                        precedence=precedence,
                        preview_suffix=preview_sfx,
                    )

                    print(f"[preview_module] Previsualizando Spec '{spec.get('id', '?')}': {cmd}",
                          file=sys.stderr)
                    os.system(cmd)

            ventana._preview_callback = _hacer_preview

            # ── 5c. Ejecutar ventana modal ───────────────────────────────
            resultado = ventana.exec_()

            if resultado != QDialog.Accepted:
                # El usuario cerró la ventana sin confirmar → usar "null"
                cadena_conf = "null"
            else:
                cadena_conf = ventana.cadena_resultado or "null"

            ops_configuradas[ffmpeg_cmd] = cadena_conf

            # ── 5d. Actualizar chain acumulada ───────────────────────────
            chain_actual = _insertar_op_en_chain(chain_actual, cadena_conf, stream_type)

    # ── 6. Retornar chain final por stdout (SIN símbolos sustituidos) ────
    print(chain_actual)
    sys.exit(0)


if __name__ == "__main__":
    main()
