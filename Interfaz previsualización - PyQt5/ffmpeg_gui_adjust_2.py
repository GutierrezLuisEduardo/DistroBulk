import sys, json, re, argparse

from PyQt5.QtWidgets import (
    QDialog, QLabel, QVBoxLayout, QHBoxLayout, QSlider, QLineEdit,
    QPushButton, QComboBox, QTextEdit, QFileDialog, QMessageBox, QApplication,
)

from PyQt5.QtCore import Qt

def assign(ap, default):
    return ap if ap != None else default

def terminado(layout: QVBoxLayout):
    layout.accept()

def sliderUpdate():
    0

def cajaUpdate(layout: QVBoxLayout, nombre:str, c:int):
    caja = getattr(layout, f"caja_{nombre}")
    slider = getattr(layout, f"slider_{nombre}")
    try:
        v = float(caja.text().replace(',','.'))
        min = slider.minimum()/c
        max = slider.maximum()/c

        if not (min <= v <= max):
            raise ValueError
        
        slider.setValue(int(round(v*c)))
        resultado[]
    except ValueError:
        QMessageBox.warning(layout, "Error",\
            f"Inválido o fuera de rango el valor para {nombre}")
        v_a = slider.value()/c
        caja.setText(f"{v_a:.3f}")

def crearRango(layout: QVBoxLayout, nombre:str, valores:list):
    try:
        min, max, default, step = map(float, valores)
    except ValueError:
        QMessageBox.critical(layout, "Error", f"Valores inválidos en rango para {nombre}")
        return
    
    c = 1000 if step < 1 else 1

    min_int = int(min*c)
    max_int = int(max*c)
    default_int = int(default*c)

    sublayout = QHBoxLayout()
    slider = QSlider(Qt.Horizontal)
    slider.setRange(min_int, max_int)
    slider.setValue(default_int)
    slider.setSingleStep(int(step*c))

    cajaTexto = QLineEdit()
    cajaTexto.setFixedWidth(100)
    cajaTexto.setAlignment(Qt.AlignRight)
    cajaTexto.setText(f'{default:.3f}')

    setattr(layout, f'slider_{nombre}', slider)
    setattr(layout, f'caja_{nombre}', cajaTexto)

    sublayout.addWidget(slider)
    sublayout.addWidget(cajaTexto)
    layout.addWidget(sublayout)

    slider.valueChanged.connect(lambda v: sliderUpdate(nombre, v, c))
    cajaTexto.editingFinished.connect(lambda: cajaUpdate(nombre, c))

def crearFileSelector(layout: QVBoxLayout, nombre:str, valores:list):
    desc, filtro, ruta0 = valores
    etiqueta = QLabel(f"Selecciona {descripcion.lower()}. Por defecto: {ruta0}")
    bt_sel = QPushButton("Seleccionar archivo")

    setattr(layout, f"etiqueta_{nombre}", etiqueta)
    layout.addWidget(etiqueta)
    layout.addWidget(bt_sel)

    bt_sel.clicked.connect(lambda: seleccionar_archivo(nombre, desc, filtro, etiqueta))

def crearListaDesplegable(layout: QVBoxLayout, nombre:str, valores:list):
def crearCampoTexto(layout: QVBoxLayout, nombre:str, valores:list):

def crearLayout(config:dict, name:str):
    layout = QVBoxLayout()
    titulo = QLabel(f"Configurando {name}")
    layout.addWidget(titulo)
    
    # Iterando las opciones de comando 
    for k in config:
        # Obteniendo nombre, tipo y valores de c/opción 
        nombre, tipo = k.split("{")
        tipo = tipo[:-1]
        valores = config[k]

        # Creando etiqueta de interfaz
        etiqueta = QLabel(nombre.replace('_', ' ') + ':')
        layout.addWidget(etiqueta)

        if tipo == "r":
            crearRango(layout, nombre, valores)
        elif tipo == "p":

        elif tipo == "l":
        elif tipo == "d":
        elif tipo == "t":

    bt_listo = QPushButton("Listo")
    bt_listo.clicked.connect(terminado)
    layout.addWidget(bt_listo)

    return layout

def interpretarInterfaz(comando:str, id:str):
    config = json.decoder.JSONDecoder.decode(comando)
    name = config.get("command_name")
    
    if name:
        # Estamos ante un comando FFMPEG
        layouts.append(crearLayout(config))
    else:
        # Comando DistroBulk
        for k,v in config:
            name = k
            layouts.append(crearLayout(v, name, id))
            

def crearVentana(layouts:list):
    class Ventana(QDialog):
        def __init__(self):
            super().__init__()
            # self.setWindowTitle()
            self.setModal(True)
            contenedor = QVBoxLayout()

            for ly in layouts:
                contenedor.addLayout(ly)

            self.setLayout(contenedor)
    ventana = Ventana()
    return ventana.exec_() == QDialog.Accepted


if __name__ == "__main__":
    # Parseo de argumentos desde la CLi
    parser = argparse.ArgumentParser(
        description="Interfaz gráfica para visualizar comandos de FFMPEG"
    )
    parser.add_argument("--comando", required=True, help="Cadena JSON con las configuraciones de comando")
    parser.add_argument("--descripcion", required=False, help="Descripción (opcional)")
    parser.add_argument("--id", required=False, help="Identificador (como referencia, opcional)")
    args = parser.parse_args()

    descripcion = assign(args.descripcion, "Sin descripción provista")
    id = assign(args.id, "---")

    # Contenedor de layouts y diccionario de resultado
    layouts = []
    resultado = {}
    
    # Inicio de ventana
    app = QApplication(sys.argv)
    interpretarInterfaz(args.comando, id, layouts)

    ventana = crearVentana(layouts)

    # Control de ventana
    sys.exit(0 if ventana else 1)


