from PyQt5.QtWidgets import (QApplication, QLabel, QPushButton, QVBoxLayout, QHBoxLayout, QFileDialog, QLineEdit, QSlider, QMessageBox, QComboBox, QTextEdit)
from PyQt5.QtWidgets import QDialog
from PyQt5.QtCore import Qt
import xml.etree.ElementTree as ET
import re, os
from configs import *

def InterfazDeComando(cmd:str,value:str,ajustes:dict,el:ET.Element,ED:dict):
    """Dado un diccionario de interfaz, muestra la GUI para aplicar y visualizar/escuchar ajustes
    La baja calidad de vista previa no refleja la calidad del archivo de salida."""

    # Diccionario temporal contenedor de la cadena de cada opción
    TempAjustes = {}

    class InterfazColorimetria(QDialog):
        def __init__(s):
            super().__init__()
            s.setWindowTitle(f'Ajustes {cmd}')
            LY = QVBoxLayout() # Layout gral.

            # Creando elementos, almacenando y añadiendo elementos
            cmLY = QVBoxLayout()
            cmLBL = QLabel(f'{el.tag} "{el.attrib["id"]}":\n{cmd}\n')
            setattr(s, f"label_{cmd}", cmLBL)
            cmLY.addWidget(cmLBL)

            for part in re.findall(r'[^;]+', value):  # Iterando sobre las opciones del comando actual
                vals = (re.search(r'\[([^$$]+)\]', part).group(1)).split(',') # Valores de opción
                opt, tipo = re.match(r'([^$$]+)\[', part).group(1).split("{")
                tipo = tipo[:-1]
                
                # Añadiendo y almacenando un Label de opción
                opLBL = QLabel(f"{opt}"); cmLY.addWidget(opLBL); setattr(s, f"label_{cmd}_{opt}", opLBL)

                if 'r' == tipo:  # Deslizador + Caja de Texto
                    sldLY = QHBoxLayout(); sld = QSlider(Qt.Horizontal)

                    k = int(1 / float(vals[3])) if float(vals[3]) < 1 else 1
                    min = int(float(vals[0]) * k); max = int(float(vals[1]) * k)
                    default = int(float(vals[2]) * k); step = int(float(vals[3]) * k)
                    
                    sld.setRange(min, max); sld.setValue(default)
                    sld.setSingleStep(step); sld.setPageStep(step)
                    box = QLineEdit(); box.setText(str(float(vals[2])))
                    box.setFixedWidth(80); box.setAlignment(Qt.AlignRight)

                    setattr(s, f"slider_{cmd}_{opt}", sld); setattr(s, f"box_{cmd}_{opt}", box)

                    sldLY.addWidget(sld); sldLY.addWidget(box); cmLY.addLayout(sldLY)

                    # Conectar eventos
                    sld.valueChanged.connect(lambda value, c=cmd, o=opt, co=k: s.rangeUD(c, o, value, co))
                    box.editingFinished.connect(lambda c=cmd, o=opt, co=k: s.boxUD(c, o, co))

                    s.rangeUD(cmd, opt, default, k)

                elif 'p' == tipo:  # Selector de Archivos
                    # Creación de elementos
                    indicador = QLabel(f"Seleccionar un {vals[0]}, por defecto: '{vals[2]}'")
                    button = QPushButton("Seleccionar Archivo")
                    # Almacenándolos
                    setattr(s, f"indicador_{cmd}_{opt}", indicador)
                    setattr(s, f"button_{cmd}_{opt}", button)
                    # Añadiéndolos
                    cmLY.addWidget(indicador)
                    cmLY.addWidget(button)
                    # Conectando botón con función de diálogo de abrir archivo
                    button.clicked.connect(lambda _, c=cmd, o=opt, v=vals: s.pathUD(c, o, v))

                    TempAjustes[opt] = f"{opt}={vals[2]}"

                elif 'l' == tipo:  # Lista Desplegable
                    lista = QComboBox() # Creación de elemento
                    setattr(s, f"lista_{cmd}_{opt}", lista)  # Almacenándolo
                    cmLY.addWidget(lista)  # Añadiéndolo
                    # Opciones y predeterminado de valores
                    lista.addItems(vals)
                    lista.setCurrentText(vals[0])

                    lista.currentTextChanged.connect(lambda text, c=cmd, o=opt: s.listUD(c, o, text))
                    s.listUD(cmd,opt,vals[0])

                elif 'd' == tipo: # Comando predefinido
                    continuar = QLabel(f"{vals[0]}")
                    # Almacenándolos
                    setattr(s, f"indicador_{cmd}_{opt}", continuar)
                    # Añadiéndolos
                    cmLY.addWidget(continuar)
                    s.comando_predefinido(cmd)
                    
                elif 't' == tipo or 'to' == tipo: # tipo texto y texto opcional
                    dscLBL = QLabel(f"{vals[0]}"); campoTED = QTextEdit(); svBTN = QPushButton("Guardar")
                    setattr(s,f"dscLBL_{cmd+opt}",dscLBL); setattr(s,f"campoTED_{cmd+opt}",campoTED); setattr(s,f"svBNT_{cmd+opt}",svBTN)
                    cmLY.addWidget(dscLBL); cmLY.addWidget(campoTED); cmLY.addWidget(svBTN)
                    # Conectar la señal textChanged a un método que acepte el argumento 'text'
                    if 'to' == tipo:
                        svBTN.clicked.connect(lambda: s.txtUD(campoTED.toPlainText(),cmd,opt,vals[-1]))
                        # AUNQUE MUESTRE EL VALOR POR DEFECTO ESTE NO SE GUARDA HASTA PRESIONAR 'GUARDAR'
                        getattr(s, f"campoTED_{cmd+opt}").setText(vals[1])
                    else:
                        svBTN.clicked.connect(lambda: s.txtUD(campoTED.toPlainText(),cmd,opt,None))
                        s.txtUD(vals[1],cmd,opt)

                else: raise InvalidElement(f"Tipo de requerimiento de interfaz tipo '{tipo}' desconocido: {cmd}, {opt}")

            LY.addLayout(cmLY)
            s.setLayout(LY)
            btVistaPrevia = QPushButton("Vista Previa")
            btVistaPrevia.clicked.connect(lambda _:s.VistaPrevia())  # Vista previa actualiza - "TVEC"
            cmLY.addWidget(btVistaPrevia)
            sigBT = QPushButton("Siguiente"); sigBT.clicked.connect(s.siguiente); cmLY.addWidget(sigBT)

        def pathUD(self, cmd, opcion, valores):
            options = QFileDialog.Options()
            options |= QFileDialog.DontUseNativeDialog  # Desactivar el diálogo nativo y usar el de Qt
            filepath, _ = QFileDialog.getOpenFileName(self, f"Seleccionar un {valores[0]}", filter=f'{valores[0]} ({valores[1]})', options=options)
            if filepath:
                getattr(self, f"indicador_{cmd}_{opcion}").setText(f"Archivo seleccionado: {filepath}")
                TempAjustes[opcion] = f"{opcion}={filepath}"

        def rangeUD(self, cmd, opcion, value, coef):
            sld: QSlider = getattr(self, f"slider_{cmd}_{opcion}")
            sld.setValue(value) 
            box: QLineEdit = getattr(self, f"box_{cmd}_{opcion}")
            val = round(value / coef , 3)
            box.setText(f"{val:.3f}")

            TempAjustes[opcion] = f"{opcion}={val}"
            print(f"Valor del deslizador {cmd}_{opcion} actualizado a: {val}")

        def boxUD(self, cmd, opcion, coef):
            box: QLineEdit = getattr(self, f"box_{cmd}_{opcion}")
            slider: QSlider = getattr(self, f"slider_{cmd}_{opcion}")
            try:
                val = float(box.text()) # Get the decimal value from the text box            
                min_val = slider.minimum()/coef; max_val = slider.maximum() / coef
                if not (min_val <= val <= max_val): raise ValueError(f"{val} está fuera de rango [{min_val}, {max_val}]")
                slider.setValue(int(val * coef))
                TempAjustes[opcion] = f"{opcion}={val:.3f}"

            except ValueError as e:
                # Show a warning if the input is invalid or out of range
                QMessageBox.warning(self, "Entrada inválida", f"El valor ingresado para '{opcion}' no es válido: {str(e)}")
                # Revert to the current slider value (converted to decimal)
                current_val = slider.value() / coef
                box.setText(f"{current_val:.3f}")

        def listUD(self, cmd, opcion, text):
            getattr(self, f"lista_{cmd}_{opcion}").setCurrentText(text)
            TempAjustes[opcion] = f"{opcion}={text}"
            
        def comando_predefinido(self, cmd):
            TempAjustes[cmd] = f"COMANDO PREDEFINIDO, SIN IMPLEMENTAR"
            
        def txtUD(s,txt,cmd,opt,me=None):
            if me != None: # ELIMINA ANTERIORES OPCIONES QUE TENGAN UN VALOR
                for o in me.split("|"): # Removiendo opciones mutuamente excluyentes
                    if TempAjustes.get(o) is not None:
                        TempAjustes.pop(o)

            getattr(s, f"campoTED_{cmd+opt}").setText(txt)
            TempAjustes[opt] = f"{opt}={txt}"

        def siguiente(self):
            opsSTACK = ":".join([TempAjustes[k] for k in TempAjustes]) 
            ajustes[cmd] = (cmd+"="+ opsSTACK) if opsSTACK not in ["", None] else "null"
            self.accept()

        def VistaPrevia(self):
            ## Función que de manera recursiva encuentre todos los subjects involucrados en la 
            # cadena del elemento hasta llegar a todos al input y split involucrados de cada subject.
            def resolverElemento(el:ET.Element, ED:dict, icc:list, FR:str) -> str:
                """
                @param el: Elemento
                @param ED: Diccionario registro de todos los elementos
                @param i0c1cn2: lista con posiciones 0: inputs; 1: cadena; 2: contador
                """
                
                if len(el) == 0: # Si Etapa
                    sbj = str(el.attrib["subject"])[:-len(el.attrib["id"])]

                    if ED[sbj]["element"].attrib.get("path") == None: # Si el subject de la etapa no es Multimedia
                        resolverElemento(el,ED,icc)
                        if not ED[sbj]["element"].attrib.get("cadena") in icc[1]:
                            icc[1] += ED[sbj]["element"].attrib.get("cadena")
                            print(f"Elemento {el.tag, el.attrib["id"]}, añadiendo cadena de su subject {ED[sbj]["element"].attrib.get("id")} con valor {ED[sbj]["element"].attrib.get("cadena")}")
                            print("Análisis recursivo del subject del subject")
                        resolverElemento(ED[sbj]["element"],ED,icc) # Añadiendo al subject del subject
                    else: # Si el subject de la etapa es Multimedia
                        if not f'-i "{ED[sbj]["element"].attrib.get("path")}" ' in icc[0]:
                            icc[0] += f'-i "{ED[sbj]["element"].attrib.get("path")}" '
                        if not ED[sbj]["element"].attrib.get("cadena") in icc[1]:
                            icc[1] += f"[{icc[2]}:v]" + FR + ED[sbj]["element"].attrib.get("cadena")
                        icc[2] += 1 # Añadir al contador de subject de multimedia que recoge del input 
                else: # Si Disposal/Mask
                    if el.tag=="Mask":
                        resolverElemento(ED[el.attrib["mask"]]["element"], ED, icc, FR)
                    for sel in el:
                        if sel.tag in ["Disposal", "Mask"]:
                            # Resolver primero la cadena completa de ese Disposal anidado
                            resolverElemento(sel, ED, icc, FR)
                            if not sel.attrib.get("cadena") in icc[1]:
                                icc[1] += sel.attrib["cadena"]
                        else: resolverElemento(sel, ED, icc, FR)
                return icc

            OPSACTUALES = ":".join([TempAjustes[k] for k in TempAjustes]) 
            if el.tag not in ["Disposal", "Mask"]:
                ajustes[cmd] = (cmd+"="+ OPSACTUALES) if OPSACTUALES not in ["", None] else "null"

            ## En este punto deben de conocerse SÓLO los inputs involucrados, hacer lo siguiente.
            InChCn = ["","",0]
            if ','.join([ajustes[k] for k in ajustes]) not in ["", " ", None]:
                PREVIASOPS = ','.join([ajustes[k] for k in ajustes]) + ","
            else: PREVIASOPS = ""
            ACTUALESOPS = cmd + "=" + ":".join([TempAjustes[k] for k in TempAjustes]) if ":".join([TempAjustes[k] for k in TempAjustes]) not in ["", " ", None] else ""
            GLOBAL = "ffmpeg -loglevel warning "
            INPUTS, ENTRADA, VISTAPREVIA = "","",""
            COMPOSICION = PREVIASOPS + ACTUALESOPS
            MAPS = '-map "[v]" '
            SALIDA = '[v]" '
            OUT = "-c:v libx264 -preset ultrafast -crf 35 -c:a aac -b:a 64k -f matroska pipe:1 | ffplay -"
            
            if el.tag == "Multimedia":
                INPUTS = f'-i "{el.attrib["path"]}" '
                ENTRADA = '-filter_complex "[0:v]'
                VISTAPREVIA  = "fps=20,"
            else:
                InChCn = resolverElemento(el,ED,InChCn,"fps=20,")
                INPUTS = InChCn[0]
                ENTRADA = f'-filter_complex "{InChCn[1]}'
                VISTAPREVIA  = ""

                if el.tag == "Etapa":
                    SUBJECTS = f"[{el.attrib["subject"]}v]"
                elif el.tag in ["Disposal","Mask"]:
                    SUBJECTS = el.attrib["subject"].replace("]","v]")

                COMPOSICION = SUBJECTS + COMPOSICION
            CMDVISTAPREVIA = GLOBAL + INPUTS + ENTRADA + VISTAPREVIA + COMPOSICION + SALIDA + MAPS + OUT

            print(f"Registro de Elementos: {ED}" + '\n'*2)
            print(f"Comando Vista Previa original: {CMDVISTAPREVIA}"+ "\n"*2)

            # 1. Extraer todos los labels definidos en split
            split_match = re.search(r'split=\d+((?:\[[^\]]+\])+)', CMDVISTAPREVIA)
            if split_match: split_labels = re.findall(r'\[([^\]]+)\]', split_match.group(1))
            else: split_labels = []
            # 2. Detectar los labels que SÍ se usan después
            used_labels = set()
            for label in split_labels:
                # buscar si aparece en el resto de la cadena, excluyendo el propio bloque de split
                after_split = CMDVISTAPREVIA[split_match.end():]
                if f'[{label}]' in after_split: used_labels.add(label)
            # 3. Construir nuevo bloque de split solo con los usados
            new_split = "split={}".format(len(used_labels))
            for label in used_labels: new_split += f'[{label}]'
            # 4. Reemplazar en el comando
            CMDVISTAPREVIA = re.sub(r'split=\d+((?:\[[^\]]+\])+)', new_split, CMDVISTAPREVIA)

            print(f"Comando reducido en splits no usados: {CMDVISTAPREVIA}" + "\n"*2)
            os.system(CMDVISTAPREVIA)
    
    viewer = InterfazColorimetria()
    viewer.exec_()  # Espera hasta que el usuario pulse “Siguiente”
    return ajustes