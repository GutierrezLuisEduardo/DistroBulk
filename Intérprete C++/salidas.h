#ifndef SALIDAS_H
#define SALIDAS_H

#include <string>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <queue>
#include <yaml-cpp/yaml.h>
#include "metadatos.h"
#include "salidas.h"
#include "recursos.h"
#include "exceptions.h"
#include "settings.h"

char* ruta = "./prueba.yaml";
YAML::Node RUTINA = YAML::LoadFile(ruta);

// ===================== Salidas =====================

// Salidas - contenedor de especificaciones de salida:
struct Salidas {
  std::vector<Spec> configs_salidas;
  Salidas(){};
};

struct Spec {
  std::string type, id;
  // Overwritten AV settings
  std::unordered_map<std::string,std::string> OVS = DAVS;
  void overwriteSettings();
  Spec(){};
};


namespace YAML {
// Sobrecarga para parsear 'Spec'
void operator >> (const Node& node, Spec& spec) {
    // Si el Spec actual de la secuencia no es un mapa
    if (!node.IsMap()) throw BadConversion(node.Mark());

    // 1. Extraer los campos principales: id y type
    // Utilizamos 'as<std::string>()' que lanza 'KeyNotFound' o 'BadConversion'
    // si la llave no existe o el valor no es convertible a string.
    spec.id = node["id"].as<std::string>();
    spec.type = node["type"].as<std::string>();

    // 2. Integrando  el resto de los campos a OVS, iterando el mapa del Spec actual
    for (YAML::const_iterator it = node.begin(); it != node.end(); ++it) {
        std::string key = it->first.as<std::string>();
        // Si la clave no es 'id' o 'type', se considera un ajuste y se almacenará como string en OVS
        if (key != "id" && key != "type") spec.OVS[key] = it->second.as<std::string>();
    }
}

// Sobrecarga para obtener un objeto Salidas a partir del nodo Salidas
void operator >> (const YAML::Node& node, Salidas& salidas) {
    if (!node.IsMap()) throw YAML::BadConversion(node.Mark());

    // 1. Acceder al nodo de 'Specs' dentro de 'Salidas'
    const Node& specs_node = node["Specs"];

    // Si no hay Specs o si estos no son secuencia
    if (!specs_node.IsDefined()) throw YAML::Exception(specs_node.Mark(), "Key 'Specs' not found in 'Salidas' block.");
    if (!specs_node.IsSequence()) throw YAML::BadConversion(specs_node.Mark());

    // 2. Iterar sobre la secuencia y convertir cada elemento a un 'Spec', a partir de la sobrecarga de Specs
    for (const auto& spec_node : specs_node) salidas.configs_salidas.push_back(spec_node.as<Spec>());
}

}
#endif