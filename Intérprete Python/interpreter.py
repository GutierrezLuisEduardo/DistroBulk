### TODO VERSA EN LA CAPACIDAD ###
from interpfunctions import *
import sys

et = ET.parse("prueba1.xml"); gui = QApplication(sys.argv)
salidas, recursos, rutina = et.find("Salidas"), et.find("Recursos"), et.find("Rutina")
################### Montado de Presets de Salida ###################
pSal = {} # Diccionario contenedor de presets de salida

if salidas is not None:  # Para cada 'Specs' crea un preset de salida correspondiente
    for specs in salidas.findall("Specs"):
        actualizarPresets(specs,"video",DEFAULTVIDEOSETTINGS,pSal)
        actualizarPresets(specs,"audio",DEFAULTAUDIOSETTINGS,pSal)
else: print("No se encontraron especificaciones de salida. Usando predeterminadas")
####################################################################

###################### Montado de composición ######################
ED = {} # Diccionario contenedor de todos los elementos
cnt=0
cntmm = 0

registrarElementos(recursos,recursos,ED)
for seg in rutina: registrarElementos(seg,seg,ED)

for mm in recursos: # Montando comandos de colorimetría y asociando cada Multimedia con un path
    # AÚN NO TIENE SUBJECT POR QUE ESTE ES BASADO EN ÍNDICE DE INPUTS Y SE
    # ASIGNARÁ TANTO EN VISTA PREVIA COMO EN MONTADO FINAL
    montarSplits(mm, ED[mm.attrib["id"]]["hijos"])
    if mm.attrib.get("type") == "video":
        montarCadenaSimple(INTERFACES, mm, ED)
    elif mm.attrib.get("type")  == "image": print(1)
    cntmm += 1


# PROBLEMAS AL AÑADIR SPLITS DE ETAPA E1L1 Y QUE D1 TOME DE AHÍ
# AL PARECER ES EN MONTARCADENACOMPLEJA, NO SE AÑADEN LOS SPLITS DE LOS ELEMENTOS CONTENIDOS   |
cmp = ""
for sg in rutina:
    for el in sg:
        if el.tag == "Etapa":
            montarCadenaSimple(INTERFACES,el,ED)
        elif el.tag in ["Disposal", "Mask"]:
            montarCadenaCompleja(INTERFACES,el,ED)


GuardarEnArchivo("Debug.txt", '\n\n'.join([f'{k}: ' + str(ED[k]["element"].attrib.get("cadena")) for k in ED ]))

####################################################################
"""NOTAS:
    # ffmpeg -y -i "paisaje1.mp4" -filter_complex_script "col.txt" -filter_complex_script "fts.txt" -map "[salida]" out28.mp4

    # Notar que esto funciona perfectamente para videos pero quizá no funcione con audios. POR ANALIZAR.
    # añadir un apartado de expresiones para aquellas operaciones que lo soporten
    # normalizar el formato de pixel a yuv420p
    # Asegurarse de que los filtros implementados (y las opciones de estos) sean compatibles con el formato YUV de pixel.

    # Considerar que para aquellos filtros que operen con planos o con componentes de color
    # se está usando aquel formato de color del que dispone el formato de pixel yuv420p normalizado. NO ES RGB.
    # Recordar que esto se debe a que el códec h264 es compatible con este formato. RECORDAR también que h264 no soporta componente alfa.
    # Hasta 08/2025 ninguna versión de FFMPEG soporta canal alfa en sus códecs, hay una opción pero es para hardware de Apple
    # La única opción para manejar transparencias parece ser el uso de chroma keying
    # Las única dos opciones para manejar transparencias son:
    # Chroma keying y lo que dice aquí: https://curiosalon.github.io/blog/ffmpeg-alpha-masking/#intermediate-codecs-with-alpha-channel-support

    # REQUIERE: Python>=3.13.5; ffmpeg version 7.1.1-1+b1, built with gcc 14 (Debian 14.2.0-19)
    # Los comandos de colorimetría requieren el orden en que fueron requeridos. 1. Normaliza y ajustar el color; 2. Aplicar LUT.
    # El orden de los filtros de colorimetría debe ser el siguiente: [eq,exposure,hue,selectivecolor,colortemperature,lut3d,colorspace]
    # Los comandos finales deben contener un -filter_complex_script para colorimetría, otro para splits y otro para composición
"""