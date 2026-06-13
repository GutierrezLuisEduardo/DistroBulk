#ifndef RUTINA_H
#define RUTINA_H

#include <string>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <yaml-cpp/yaml.h>
#include "metadatos.h"
#include "salidas.h"
#include "recursos.h"
#include "exceptions.h"
#include "settings.h"

// ====================== Rutina ======================

void assertMapNode(const YAML::Node &sN, std::string k) {
  if (!sN[k].IsDefined()) throw YAML::Exception(
    sN.Mark(), "No hay "+k);
};

// Operaciones de tipo específico aplicables sobre un Stream
struct Operations {
  std::vector<std::string> sequence = {"null"};
  std::string type; // Operaciones para Etapa, Disposal o Mask
  Operations(){};
};

// Contenedor de Streams.
struct Rutina {
  std::unordered_set<std::string> streams_rutina;
  Recursos rsrcs;
  Rutina(Recursos& r) : rsrcs(r) {};
  void fetchStreams(YAML::Node nd&) {
    // ¡No necesariamente los Streams están contenidos en Segmentos!
    for (YAML::const_iterator it = nd.begin(); it != nd.end(); it++) {
      std::string k = it->first.as<std::string>();
      if (k=="Etapa") {
        // Iterar en las Etapas y resolver c/u
        for (YAML::const_iterator iitt = it->begin(); iitt!=it->end(); iitt++) {
          Etapa aux = Etapa(false);
          *iitt >> aux;

          if (rut.rsrcs.recursos_multimedia.count(sbj)!=0) {
          aux.subject = rut.rsrcs.recursos_multimedia[sbj];
          } else if (rut.elementos.count(sbj)!=0) {
          aux.subject = rut.elementos[sbj];
          } else throw Exception(
            etapa.Mark(),"Sin Subject heredado ni propio en Etapa");

          aux.fetchProperData(etapa);
          rut.elementos.emplace(aux.id, etapa);
        }
      }
      else if (k="Disposal") {
        // Iterar en el nodo Disposal actual
      }
      else if (k = "Mask") {
        // Iterar en el nodo Mask actual
      }
      else if (k="Segmento")  {
        // Iterar en el nodo Segmento actual
      }
    }
  };
};

// Video-stream, contempla un conjunto de operaciones aplicables a sí
struct Stream {
  std::string id, entrance, walkout, comp_chain;
  Operations apply;
  std::unordered_set<int> iindxs;
  float i,f;

  // Almacena operaciones bajo apply
  void almacenarOperations (const YAML::Node &streamNode) {
    std::string tmpAppl = streamNode["apply"].as<std::string>();
    std::stringstream ss(tmpAppl);
    std::string term;

    // Leer cada término separado por coma
    while (std::getline(ss, term, ',')) {
      // Eliminar espacios al inicio y final
      term.erase(std::remove_if(term.begin(), term.end(), ::isspace), term.end());
      // Solo añadir si el término no está vacío
      if (!term.empty()) apply.sequence.push_back(term);
    }

    apply.sequence.erase(apply.sequence.begin());
  };

  // Recoge atributos de Stream
  void fetchProperData(const YAML::Node &streamNode) {
    // Atributos propios
    assertMapNode(streamNode, "id");
    assertMapNode(streamNode, "entrance");
    assertMapNode(streamNode, "walkout");
    assertMapNode(streamNode, "i");
    assertMapNode(streamNode, "f");

    id = streamNode["id"].as<std::string>();
    i = streamNode["i"].as<float>();
    f = streamNode["f"].as<float>();

    // Operaciones bajo apply
    this->almacenarOperations(streamNode);
  };
};

// Stream directo de archivo
struct SourceStream : Stream {
  // Ruta del archivo e índice del mismo en FFMPEG inputs
  std::pair<std::string, int> path_index;
};

// Stream originado de un mapeo
struct PrecededStream : Stream {
  std::string containerSegmentId = "";
  bool underSegment;
  Stream subject;

  void fetchProperData(YAML::Node &streamNode) {
    // Carcs. grales.
    Stream::fetchProperData(streamNode);
  };
};

// Etapa - secuencia de operaciones simple
struct Etapa : PrecededStream {
  Etapa(bool c) {
    underSegment = c;
  };

  void fetchProperData(YAML::Node &streamNode) {
    // Carcs. grales.
    PrecededStream::fetchProperData(streamNode);
    // Carcs. particulares
    if (underSegment==false){
      assertMapNode(streamNode, "subject");
      std::string sbj = streamNode["subject"].as<std::string>();

      if (elementos.count(sbj)!=0)  subject = elementos[sbj];
      else throw YAML::Exception(
        streamNode.Mark(),"Sin Subject heredado ni propio en Etapa");
    } else { 
      if (elementos.count(containerSegmentId)>0) subject = elementos[containerSegmentId].subject;
      else throw YAML::Exception(
        streamNode.Mark(),"Sin Subject heredado ni propio en Etapa");
    }

    // Operaciones soportadas
    apply.type = "Etapa";
  };
};

// Stream producto de varios PrecededStreams
struct PrecededContainer : PrecededStream {
    std::vector<PrecededStream*> contenido;
};

// Segmento - sección semántica de video
struct Segmento : PrecededContainer {
};

// Mask - superposición visual de streams
struct Mask: PrecededContainer {
  std::string drivenby;
  // Multimedia del que se tomará el path, si es drivenby image.
  // De lo contrario recibe un Stream.
  PrecededStream* masksrc;
};

// Disposal - distribución visual de streams
struct Disposal: PrecededContainer {
};

namespace YAML {
  // Sobrecarga para obtener un objeto Stream dado un nodo Stream
  void operator >> (const Node &node, Stream& strm) {
    // Si el Stream actual de la secuencia no es un mapa
    if (!node.IsMap()) throw BadConversion(node.Mark());

    // Extraer atributos generales y particulares del nodo
    strm.fetchProperData(node);
  };

  // Sobrecarga para obtener un objeto Rutina dado un nodo Rutina
  void operator >> (const Node &node, Rutina rut) {
    if (!node.IsMap()) throw Exception(
      node.Mark(), "Rutina debe ser un mapa.");

      rut.fetchStreams(node);

      
    // Operaciones particulares en caso de estar desperdigados
    if (etapas.IsDefined()) {
      Etapa aux;
      for (Node etapa : etapas) {
        aux.underSegment = false;
        assertMapNode(etapa, "subject");
        std::string sbj = etapa["subject"].as<std::string>();

        if (rut.rsrcs.recursos_multimedia.count(sbj)!=0) {
        aux.subject = rut.rsrcs.recursos_multimedia[sbj];
        } else if (rut.elementos.count(sbj)!=0) {
        aux.subject = rut.elementos[sbj];
        } else throw Exception(
          etapa.Mark(),"Sin Subject heredado ni propio en Etapa");

        aux.fetchProperData(etapa);
        rut.elementos.emplace(aux.id, etapa);
      }
    }
  };
}

/*
Tengo que cargar los Streams (Segmento, Disposal, Mask, Etapa) para
registrarlos en el unordered_map elementos dentro del struct Rutina.
Aunque todos son subclase de Stream tienen particularidades, como
algunos atributos extra y la capacidad de contener otros Streams.
Etapa no puede contener.

Rutina es un mapa, debe iterarse sobre el mapa y así descubrir los
streams. Si la rutina incluye segmentos, esto será iterar sobre
segmentos, pero puede no incluirlos y utilizar directamente otros 
Streams.

Se itera sobre streams y es sobre uno de 4 nodos posibles, el nodo de
Segmentos, Etapas, Disposals o Masks. Además puede haber nodos como
Etapa, Disposal y Mask, ya no contenidos por un Segmento, después de
un segmento.

Entonces tengo que manejar las Etapas con una función simple, pues no
contienen Streams anidados. El resto de Streams manejarlos de manera
recursiva con una función abstracta que considere particularidades de
Disposal, Mask y Segmento.
*/

#endif