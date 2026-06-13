import json, argparse, subprocess

def assign(ap, default):
    return ap if ap != None else default

def assertEntry(config:dict, key:str):
    temp = config.get(key)
    assert temp, f"{key} debería de existir"
    return temp

def copyCommandsConfig(config:dict, commands:list=[]) -> dict:
    # Comandos a copiar y diccionario temporal que los almacenará
    if len(commands) == 0:
        commands = assertEntry(config, "commands")
    temp = {}

   # Guardando las configuraciones de los comandos
    for cmd in commands:
        if commandType(comandos[cmd]) == "ffmpeg":
            # Guardar directamente
            temp[cmd] = comandos[cmd]
        else:
            # Interpretar y guardar
            temp[cmd] = interpretaComando(cmd)
    
    return temp

def unionHandle(config:dict) -> dict:
    return copyCommandsConfig(config)

def linkHandle(config:dict) -> dict:
    mappings = assertEntry(config, "mappings")
    commands = assertEntry(config, "commands")

    # Copiando configuraciones de comandos por enlazar
    temp = copyCommandsConfig(config, commands)

    # Sobreescibiendo c/configuración por referencia al comando
    # principal en el resto de comandos sujetos
    for mp in mappings:
        options = mp.split(":")
        cnt = 1
        for opt in options[1:]:
            if opt != "":
                temp[commands[cnt]] = f"&{temp[commands[1]]}"
            cnt+=1

    return temp

def referenceHandle(config:dict) -> dict:
    return copyCommandsConfig(config,[assertEntry(config,"command")])


def discardHandle(config:dict) -> dict:
    "Elimina las entradas para las opciones descartadas"

    command = assertEntry(config, "command")
    options = assertEntry(config, "options")

    temp = copyCommandsConfig(config,[command])

    llaves_a_eliminar = []
    for k in comandos[command].keys():
        if k.split("{")[0] in options:
            llaves_a_eliminar.append(k)
    
    for k in llaves_a_eliminar:
        del temp[command][k]

    return temp

def ffmpegHandle(config:dict):
    return config
                                                                        
def interpretaComando(name:str):
    """
    Interpreta un comando de cualquier tipo, alistando una interfaz
    :param name: Nombre de comando a interpretar
    :type name: str
    """
    config = comandos[name]
    config["command_name"] = name

    # Obteniendo tipo de comando
    tc = commandType(config)

    return functions[tc](config)

def commandType(config:dict):
    "Retorna el tipo de comando"
    DB_type = config.get("DB_type")

    if DB_type: return DB_type
    else: return "ffmpeg"

def main(comando:str, descripcion:str, id:str, gp:str):
    json_string = json.dumps(interpretaComando(comando), \
                             ensure_ascii=False)
    
    print(json_string)

    subprocess.run("python3", gp, "--comando", json_string,
        "--descripcion", descripcion, "--id", id)



if "__main__" == __name__:
    parser = argparse.ArgumentParser(description="""
Intermediario entre el intérprete de YAML y la interfaz de ajuste
de FFMPEG.\n
                                     
Este programa se ejecuta enviando el nombre del comando a visualizar
y, sin importar el tipo de comando, ejecutará la interfaz adecuada.\n
                                     
Cómo usarlo:\npython3 orquestador_de_interfaz.py\n
    --comando -> Comando a ejecutar\n
    --descripcion -> Describe qué hace el comando (opcional)\n
    --id -> ID del Stream por modificar (como referencia, opcional)
    --json_path -> Ruta al JSON con los comandos
    --gui_path -> Ruta al script de la interfaz
""")
    
    parser.add_argument('--comando', type=str, required=True)
    parser.add_argument('--descripcion', type=str, required=False)
    parser.add_argument('--id', type=str, required=False)
    parser.add_argument('--json_path', type=str, required=False)
    parser.add_argument('--gui_path', type=str, required=False)
    args = parser.parse_args()


    comando = args.comando
    descripcion = assign(args.descripcion, "Sin descripción\
                         proporcionada.")
    id = assign(args.id, "---")
    path = assign(args.json_path, "./comandos.json")
    gui_path = assign(args.gui_path, "./ffmpeg_gui_adjust.py")
    

    # Cargar catálogo de todos los comandos desde el JSON
    with open(path, 'r') as jf:
        comandos = json.load(jf)

    jf.close()

    # Catálogo de handlers para distintos tipos de comando
    functions  = {
        "union": unionHandle,
        "link": linkHandle,
        "reference": referenceHandle,
        "discard": discardHandle,
        "ffmpeg": ffmpegHandle
    }

    main(comando, descripcion, id, gui_path)