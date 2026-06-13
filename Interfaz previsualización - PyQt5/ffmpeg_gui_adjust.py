""" CÓMO USARLO:
python3 ffmpeg_gui_adjust.py \
    --comando eq \
    --definicion "contrast{r}[0.0,2.0,1.0,0.01];brightness{r}[-1.0,1.0,0.0,0.01]" \
    --ajustes '{"eq": null}' \
    --id "filtro1"
"""

"""COMO QUIERO QUE SE USE:
python3 ffmpeg_gui_adjust.py \
    --comando -> Cadena JSON
    --descripcion -> Descripción del comando (opcional)
    --id -> ID del Stream (como referenca, opcional)
"""

import sys, json, re, argparse

from PyQt5.QtWidgets import (
    QDialog, QLabel, QVBoxLayout, QHBoxLayout, QSlider, QLineEdit,
    QPushButton, QComboBox, QTextEdit, QFileDialog, QMessageBox, QApplication
)
from PyQt5.QtCore import Qt


def abrir_interfaz_comando(comando: str, definicion_comando: str, ajustes: dict, id_: str):
    """
    Abre una ventana modal para configurar los parámetros de un comando FFmpeg.
    """
    ajustes_temporales = {}
  
    class VentanaAjustes(QDialog):
        def __init__(self):
            super().__init__()
            self.setWindowTitle(f'Ajustes del comando: {comando}')
            self.setModal(True)
            self.resize(600, 400)

            layout_principal = QVBoxLayout()
            layout_contenido = QVBoxLayout()

            titulo = QLabel(f'"{id_}":\nConfigurando → {comando}')
            titulo.setStyleSheet("font-weight: bold; margin: 10px 0;")
            layout_contenido.addWidget(titulo)

            for parte in re.findall(r'[^;]+', definicion_comando):
                parte = parte.strip()
                if not parte:
                    continue

                match = re.match(r'([^ {]+){([^}]+)}', parte)
                if not match:
                    continue
                nombre_opcion, tipo_interfaz = match.groups()

                m_valores = re.search(r'\[([^]]+)\]', parte)
                if not m_valores:
                    continue
                valores_str = m_valores.group(1)
                valores = [v.strip() for v in valores_str.split(',')]

                etiqueta = QLabel(nombre_opcion.replace('_', ' ').title() + ':')
                layout_contenido.addWidget(etiqueta)

                if tipo_interfaz == 'r':  # Rango numérico
                    self.crear_control_rango(layout_contenido, nombre_opcion, valores, ajustes_temporales)

                elif tipo_interfaz == 'p':  # Selector de archivo
                    self.crear_selector_archivo(layout_contenido, nombre_opcion, valores, ajustes_temporales)

                elif tipo_interfaz == 'l':  # Lista desplegable
                    self.crear_lista_desplegable(layout_contenido, nombre_opcion, valores, ajustes_temporales)

                elif tipo_interfaz == 'd':  # Comando predefinido (informativo)
                    info = QLabel(valores[0])
                    layout_contenido.addWidget(info)
                    ajustes_temporales[nombre_opcion] = f"{nombre_opcion}"

                elif tipo_interfaz in ('t', 'to'):  # Texto obligatorio/opcional
                    excluyentes = valores[-1] if tipo_interfaz == 'to' and '|' in valores[-1] else None
                    self.crear_campo_texto(layout_contenido, nombre_opcion, valores, ajustes_temporales, excluyentes)

            boton_aceptar = QPushButton("Aceptar")
            boton_aceptar.clicked.connect(self.guardar_y_cerrar)
            layout_contenido.addWidget(boton_aceptar)

            layout_principal.addLayout(layout_contenido)
            self.setLayout(layout_principal)

        # === Métodos auxiliares (iguales a los tuyos, solo con pequeños ajustes de robustez) ===

        def crear_control_rango(self, layout, opcion, valores, temp_ajustes):
            try:
                min_val, max_val, defecto, paso = map(float, valores)
            except ValueError:
                QMessageBox.critical(self, "Error", f"Valores inválidos en rango para {opcion}")
                return

            coef = 1000 if paso < 1 else 1  # Usamos precisión de 3 decimales
            min_int = int(min_val * coef)
            max_int = int(max_val * coef)
            defecto_int = int(defecto * coef)

            layout_horizontal = QHBoxLayout()
            slider = QSlider(Qt.Horizontal)
            slider.setRange(min_int, max_int)
            slider.setValue(defecto_int)
            slider.setSingleStep(int(paso * coef))

            caja_texto = QLineEdit()
            caja_texto.setFixedWidth(100)
            caja_texto.setAlignment(Qt.AlignRight)
            caja_texto.setText(f"{defecto:.3f}")

            setattr(self, f"slider_{opcion}", slider)
            setattr(self, f"caja_{opcion}", caja_texto)

            layout_horizontal.addWidget(slider)
            layout_horizontal.addWidget(caja_texto)
            layout.addLayout(layout_horizontal)

            slider.valueChanged.connect(lambda v: self.actualizar_desde_slider(opcion, v, coef, temp_ajustes))
            caja_texto.editingFinished.connect(lambda: self.actualizar_desde_caja(opcion, coef, temp_ajustes))

            temp_ajustes[opcion] = f"{opcion}={defecto:.3f}"

        def actualizar_desde_slider(self, opcion, valor_int, coef, temp_ajustes):
            caja = getattr(self, f"caja_{opcion}")
            valor_real = round(valor_int / coef, 3)
            caja.setText(f"{valor_real:.3f}")
            temp_ajustes[opcion] = f"{opcion}={valor_real}"

        def actualizar_desde_caja(self, opcion, coef, temp_ajustes):
            caja = getattr(self, f"caja_{opcion}")
            slider = getattr(self, f"slider_{opcion}")
            try:
                valor = float(caja.text().replace(',', '.'))
                min_val = slider.minimum() / coef
                max_val = slider.maximum() / coef
                if not (min_val <= valor <= max_val):
                    raise ValueError
                slider.setValue(int(round(valor * coef)))
                temp_ajustes[opcion] = f"{opcion}={valor:.3f}"
            except ValueError:
                QMessageBox.warning(self, "Valor inválido", f"El valor para '{opcion}' no es válido o está fuera de rango.")
                valor_actual = slider.value() / coef
                caja.setText(f"{valor_actual:.3f}")

        def crear_selector_archivo(self, layout, opcion, valores, temp_ajustes):
            descripcion, filtro, ruta_defecto = valores
            etiqueta = QLabel(f"Seleccionar {descripcion.lower()}. Por defecto: {ruta_defecto}")
            boton = QPushButton("Seleccionar archivo")

            setattr(self, f"etiqueta_{opcion}", etiqueta)
            layout.addWidget(etiqueta)
            layout.addWidget(boton)

            boton.clicked.connect(lambda: self.seleccionar_archivo(opcion, descripcion, filtro, temp_ajustes, etiqueta))
            temp_ajustes[opcion] = f"{opcion}={ruta_defecto}"

        def seleccionar_archivo(self, opcion, descripcion, filtro, temp_ajustes, etiqueta):
            archivo, _ = QFileDialog.getOpenFileName(self, f"Seleccionar {descripcion}", filter=filtro)
            if archivo:
                etiqueta.setText(f"Seleccionado: {archivo}")
                temp_ajustes[opcion] = f"{opcion}={archivo}"

        def crear_lista_desplegable(self, layout, opcion, valores, temp_ajustes):
            combo = QComboBox()
            combo.addItems(valores)
            combo.setCurrentText(valores[0])
            setattr(self, f"combo_{opcion}", combo)
            layout.addWidget(combo)
            combo.currentTextChanged.connect(lambda texto: temp_ajustes.update({opcion: f"{opcion}={texto}"}))
            temp_ajustes[opcion] = f"{opcion}={valores[0]}"

        def crear_campo_texto(self, layout, opcion, valores, temp_ajustes, excluyentes):
            descripcion = valores[0]
            valor_defecto = valores[1] if len(valores) > 1 and valores[1] != "NONE" else ""

            label_desc = QLabel(descripcion)
            campo_texto = QTextEdit()
            campo_texto.setFixedHeight(80)
            boton_guardar = QPushButton("Guardar texto")

            setattr(self, f"campo_{opcion}", campo_texto)

            layout.addWidget(label_desc)
            layout.addWidget(campo_texto)
            layout.addWidget(boton_guardar)

            if valor_defecto:
                campo_texto.setPlainText(valor_defecto)

            boton_guardar.clicked.connect(lambda: self.guardar_texto(opcion, campo_texto.toPlainText(), temp_ajustes, excluyentes))

            if valor_defecto:
                temp_ajustes[opcion] = f"{opcion}={valor_defecto}"

        def guardar_texto(self, opcion, texto, temp_ajustes, excluyentes):
            if excluyentes:
                for excl in excluyentes.split('|'):
                    temp_ajustes.pop(excl, None)
            temp_ajustes[opcion] = f"{opcion}={texto}"

        def guardar_y_cerrar(self):
            cadena_ajustes = ":".join(ajustes_temporales.values())
            ajustes[comando] = f"{comando}={cadena_ajustes}" if cadena_ajustes else "null"
            self.accept()

    ventana = VentanaAjustes()
    return ventana.exec_() == QDialog.Accepted


def main():
    parser = argparse.ArgumentParser(
        description="Interfaz gráfica para visualizar comandos de FFMPEG"
    )
    parser.add_argument("--comando", required=True, help="Cadena JSON con las configuraciones de comando")
    parser.add_argument("--descripcion", required=False, help="Descripción (opcional)")
    parser.add_argument("--id", required=False, help="Identificador (como referencia, opcional)")

    args = parser.parse_args()

    try:
        ajustes_dict = json.loads(args.ajustes)
        if not isinstance(ajustes_dict, dict):
            raise ValueError("El parámetro ajustes debe ser un objeto JSON")
    except json.JSONDecodeError as e:
        print(f"Error al parsear el JSON de ajustes: {e}", file=sys.stderr)
        sys.exit(1)

    app = QApplication(sys.argv)
    resultado = abrir_interfaz_comando(
        comando=args.comando,
        definicion_comando=args.definicion,
        ajustes=ajustes_dict,
        id_=args.id_
    )

    # Al cerrar la ventana, imprimimos el diccionario actualizado para que el llamador lo capture
    print(json.dumps(ajustes_dict, ensure_ascii=False))
    sys.exit(0 if resultado else 1)


if __name__ == "__main__":
    main()