from PyQt5.QtWidgets import QApplication
import xml.etree.ElementTree as ET
from interfaz import *
from configs import *

def montarSplits(el:ET.Element, hijos:list) -> str:
    if not hijos:
        el.attrib["splits"] = ""
        print(f"ELEMENTO {el.tag + " " + el.attrib["id"]} no tiene HIJOS: SIN SPLITS.")
        return ""
    
    cadena = (
        (f'[{el.attrib.get("subject")}v]'
        if el.attrib.get("subject") != None  and el.tag != "Multimedia" else
        f'[{el.attrib["id"]}v]') +
        f'split={len(hijos)}' + 
        ''.join([f'[{el.attrib["id"]}{hijo}v]' for hijo in hijos]) + ';'
    )

    """
    Montado el split de Etapae1l1 como [e1l1v]split=1[e1l1D1v];
    Montado el split de Etapae2l2 como [e2l2v]split=1[e2l2D1v];
    registrado elemento Disposal D1
    """

    el.attrib["splits"] = cadena
    return cadena

def detectarErrores(el:ET.Element):
    if el.attrib.get("id") not in ["", " ", None]:
        cE = f"{el.tag} {el.attrib.get("id")}"
    else: raise InvalidElement(f"{el.tag} sin ID")
    
    if el.tag == "Multimedia":
        if el.attrib.get("path") == None:
            raise InvalidElement(f"{cE}: No contiene path")
        if el.attrib.get("type") == None:
            raise InvalidElement(f"{cE}: No contiene type")
    elif el.tag in ["Mask", "Disposal"]:
        if len(el) < 2:
            raise InvalidElement(f"{cE}: No contiene al menos dos streams")
        if el.tag == "Mask" and el.attrib.get("mask") == None:
            raise InvalidElement(f"{cE}: No se ha especificado máscara")
    elif el.tag == "Etapa":
        if len(el)>0:
            raise InvalidElement(f"{cE}: No puede contener otros elementos")
    if el.attrib.get("apply") not in ["", " ", None]:
        for op in el.attrib["apply"].split(","):
            if op not in INTERFACES: 
                raise InvalidElement(f"{cE}: No implementada la operación {op}")
    else:
        if el.tag in ["Etapa", "Disposal", "Mask", "Multimedia"]:
            el.attrib["apply"] = "null"
        else: pass

def registrarElementos(container:ET.Element, segment:ET.Element, ED:dict):
    """Registra cada elemento contenido, de manera recursiva, dentro
    del diccionario contenedor de todos los elementos"""

    for el in container:
        detectarErrores(el)
        ED[el.attrib["id"]] = {"element":el,"hijos":[]}
        if len(el) > 0: registrarElementos(container=el,segment=segment,ED=ED)
        if el.tag != "Multimedia": asignarSubject(el,segment,ED)
        print(f"registrado elemento {el.tag} {el.attrib["id"]}"+'\n')

def asignarSubject(el:ET.Element, segment:ET.Element, ED:dict):
    """
    @param el: Elemento con hijos
    @param segment: Segmento contenedor, para posible herencia
    @param ED: Diccionario de elementos global
    \nAsigna precedencia de stream a todos los subelementos de un elemento, leyendo el `subject`
    propio del mismo o heredándolo de su segmento contenedor. Recursiva para elementos complejos.
    Añade como hijo de su elemento de precedencia a cada subelemento.
    """
    if len(el)>0: 
        el.attrib["subject"] = ''.join([f"[{ssel.attrib["id"] + el.attrib["id"]}v]" for ssel in el])
        for ssel in el:
            ED[ssel.attrib["id"]]["hijos"].append(el.attrib["id"])
            montarSplits(ssel,ED[ssel.attrib["id"]]["hijos"])
            print(f"Montado el split de {ssel.tag+ssel.attrib["id"]} como {ssel.attrib["splits"]}")

        if el.tag == "Mask": # Además, por si fuera máscara...
            el.attrib["subject"]+=f"[{el.attrib["mask"] + el.attrib["id"]}]"
            ED[el.attrib["mask"]]["hijos"].append(el.attrib["id"])
            montarSplits(ED[el.attrib["mask"]]["element"],ED[el.attrib["mask"]]["hijos"])
        # Añadido en este punto el id del elemento al listado de hijos de sus stream de precedencia

    else: # Si es Etapa
        if el.tag == "Etapa":
            try:
                if el.attrib.get("subject") == None:
                    el.attrib["subject"] = segment.attrib["subject"]
                el.attrib["subject"] += el.attrib["id"]
            except:
                raise InvalidElement(f"{el.tag}, {el.attrib.get('id')}: SIN subject especificado ni heredado.")
            # En este punto el 'el' TIENE un subject heredado o propio
            ED[el.attrib["subject"][:-len(el.attrib["id"])]]["hijos"].append(el.attrib["id"])
            montarSplits(el,ED[el.attrib["id"]]["hijos"])
            # Añadido en este punto el id del elemento al listado de hijos de su stream de precedencia

def montarCadenaSimple(IFS:dict, el:ET.Element, ED:dict):
    """
    @param IFS: Diccionario de interfaces prediseñadas para la **InterfazDeComando**
    @param el: Componente (**con atributo `apply` no vacío**) simple para el que se escribirá la cadena de composición 
    Guarda dentro de cada elemento el diccionario de interfaces requeridas y el de ajustes,\
    muestra la interfaz de ajustes para c/operación para posteriormente montar la cadena co\
    rrespondiente al elemento en cuestión y almacenarla dentro del mismo. Finalmente añade el \
    elemento al diccionario de elementos 
    """

    el.attrib["interfaces"] = {}; el.attrib["ajustes"] = {} # Subdiccionarios para interfaces/ajustes de c/opción
    n = 0
    for cmd in el.attrib["apply"].split(","): # Todos los comandos son el filtro null por ahora
        el.attrib["interfaces"][cmd] = IFS[cmd]; el.attrib["ajustes"][cmd] = "null"

    for cmd in el.attrib["apply"].split(","): 
        cadena = ( 
            (f'[{el.attrib["subject"]}v]' + ED[el.attrib["subject"][:-len(el.attrib["id"])]]["element"].attrib["cadena"] if el.tag!="Multimedia" else "")+ 
            ','.join([el.attrib["ajustes"][op] for op in el.attrib["ajustes"]]) + 
            f'[{el.attrib["id"]}v]' + ";" + el.attrib["splits"])
        el.attrib["cadena"] = cadena

        InterfazDeComando(cmd,el.attrib["interfaces"][cmd],el.attrib["ajustes"],el, ED)
        cadena = ( 
            (f'[{el.attrib["subject"]}v]' + ED[el.attrib["subject"][:-len(el.attrib["id"])]]["element"].attrib["cadena"] if el.tag!="Multimedia" else "")+ 
            ','.join([el.attrib["ajustes"][op] for op in el.attrib["ajustes"]]) + 
            f'[{el.attrib["id"]}v]' + ";" + el.attrib["splits"])
        el.attrib["cadena"] = cadena

    # Aunque la cadena ya se guardó dentro del elemento, se devuelve por si es necesario actualizar/sumar cadenas
    print(f"Montada la cadena de {el.tag} {el.attrib["id"]}, como {cadena}")
    return cadena

def Nested2Str(aD:dict):
    """Convierte recursivamente cualquier subdiccionario de aD en una cadena
    ';'-separada que sustituye a ese subdiccionario en su clave original."""
    for k, v in list(aD.items()):
        if isinstance(v, dict):
            Nested2Str(v)  # primero procesar el subdiccionario
            aD[k] = ';'.join(v.values())  # luego reemplazar por string final
        elif not isinstance(v, str):
            aD[k] = str(v)  # si no es string, forzar a string

def montarCadenaCompleja(itfcs:dict, el:ET.Element, ED:dict) -> str:
    """
    Monta cadenas de componentes simples dentro de una estructura compleja
    respetando la anidación en `aE` y devolviendo la cadena completa concatenada.
    """
    # Diccionarios: anidación estructural; interfaces y ajustes de c/opción
    el.attrib["anidacion"] = {}; el.attrib["interfaces"] = {}; el.attrib["ajustes"] = {} 
    # Subdiccionarios para interfaces/ajustes de c/opción
    el.attrib["interfaces"][el.attrib["apply"]]  = ""; el.attrib["ajustes"][el.attrib["apply"]]  = ""

    montarSplits(el,ED[el.attrib["id"]]["hijos"])

    cadena = ""
    for subel in el:
        if len(subel) > 0:
            cadena_sub = montarCadenaCompleja(itfcs, subel, ED)  # devuelve cadena
            el.attrib["anidacion"][subel.attrib["id"]] = cadena_sub
        else:
            el.attrib["anidacion"][subel.attrib["id"]] = montarCadenaSimple(itfcs, subel, ED)
        cadena += el.attrib["anidacion"][subel.attrib["id"]] + ';'

    # Una vez construido el diccionario anidado, generamos la cadena
    Nested2Str(el.attrib["anidacion"])
    cadena += (
        ';'.join(el.attrib["anidacion"].values()) + ';' 
        + ''.join([f"[{i}v]" for i in el.attrib["subject"].split(",")])
        + (f'[{el.attrib["mask"]}v]' if el.tag=="Mask" else "")
    )
    cadena += cadena + el.attrib.get("ajustes").get(el.attrib["apply"]) + f'[{el.attrib["id"]}v]'

    el.attrib["cadena"] = cadena + ";" + el.attrib["splits"]
    InterfazDeComando(el.attrib["apply"], INTERFACES[el.attrib["apply"]], el.attrib["ajustes"], el, ED)

    print(f"Montada la cadena de {el.tag} {el.attrib["id"]}, como {cadena}")
    return cadena

def GuardarEnArchivo(path:str, contenido:str):
    with open(path, mode="w+", encoding='utf-8') as registro:
        try: registro.write(contenido); registro.close()
        except: print("No fue posible guardar el contenido")

def actualizarPresets(sp:ET.Element, tp:str, st:dict, pSal:dict):
    """@param sp: Elemento `Specs` con los subelementos a sobreescribir
    @param tp: Cadena que especifica el tipo de `Multimedia` al que se dirigen los ajustes
    @param st: Diccionario con las especificaciones predeterminadas
    Aplica especificaciones predeterminadas para el tipo de multimedia requerido y sobreescribe\
    aquellas requeridas en el Specs de salida correspondiene"""
    if sp.attrib["type"] == tp:
        pSal[sp.attrib["id"]] = st
        for key in st:
            pSal[sp.attrib["id"]][key] = (sp.find(key).text if sp.find(key).text else st[key])
    else: pass