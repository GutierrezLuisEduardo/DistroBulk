#ifndef RECURSOS_H
#define RECURSOS_H
#include "metadatos.h"
#include "salidas.h"
#include "recursos.h"
#include "exceptions.h"
#include "settings.h"
#include "rutina.h"
#include <iostream>
#include <vector>
#include <sstream>
#include <algorithm>
#include <set>
#include <yaml-cpp/yaml.h>

// ===================== Recursos =====================

// Recursos - contenedor de recursos a utilizar:
struct Recursos {
  std::unordered_set<std::string> recursos_multimedia;
  void fetchResources(YAML::Node &R);
  Recursos(){};
};

// Multimedia - elemento de tipo Stream: selección de archivos de video, audio o imagen
struct Multimedia: SourceStream {
  std::string filetype;
  void fetchProperData(YAML::Node &streamNode) {
    // Carcs. grales.
    Stream::fetchProperData(streamNode);

    // Carcs. particulares
    veridMapNodeExc(streamNode, "filetype");
    veridMapNodeExc(streamNode, "path");

    filetype = streamNode["filetype"].as<std::string>();
    // Si el path no coincide con el de otro Recurso
    path_index.first = streamNode["path"].as<std::string>();
    if (paths.emplace(path_index.first).second==false) throw YAML::Exception (
      streamNode.Mark(),"Path usado en dos Recursos");
    else path_index.second = input_count++;

    // Multimedia, compatible con operaciones de Etapa
    apply.type = "Etapa";
  }
};

namespace YAML {
  // Sobrecarga para obtener un objeto Stream dado un nodo Stream
  void operator >> (const Node &node, Stream& strm) {
    // Si el Stream actual de la secuencia no es un mapa
    if (!node.IsMap()) throw BadConversion(node.Mark());

    // Extraer atributos generales y particulares del nodo
    strm.fetchProperData(node);
  };

  // Sobrecarga para obtener un objeto Recursos dado un nodo Recursos
  void operator >> (const Node &node, Recursos recur) {

    if (!node.IsMap()) throw Exception(node.Mark(),
    "Recursos debe ser un mapa");
    
    Node multis = node["Multimedia"];
    if (!multis.IsDefined())  throw Exception(
      node.Mark(), "No hay Multimedia");
    if (!multis.IsSequence()) throw Exception(
      node.Mark(), "Multimedia debe ser secuencia");

    // Iterar sobre la secuencia
    for (const auto& multi : multis) {
      // Obtiene Multimedia a partir de c/elemento, a través de la sobrecarga 
      veridMapNodeExc(multi, "id");
      std::string auxid = multi["id"].as<std::string>();
      recur.recursos_multimedia.emplace(auxid);
      elementos.emplace(auxid, multi.as<Multimedia>());
    }
  };
};

#endif