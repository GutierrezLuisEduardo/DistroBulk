#ifndef VIDEOPROJECT_H
#define VIDEOPROJECT_H

#include "settings.h"

class VideoProject {
public:
  // Colección de id's para Multimedia
  std::vector<std::string> recursos_multimedia;
  // Colección de id's para Streams de rutina
  std::vector<std::string> elementos_rutina;
  // Catálogo de rutas a archivos; k: path, v: posición de input 
  std::unordered_map<std::string,int> paths;
  // Catálogo de todos los elementos; k: id, v: puntero a Stream
  std::unordered_map<std::string,Stream*> elementos;
  // Catálogo de splits; k: id, v: Split
  std::unordered_map<std::string,Split*> splits;
  // Catálogo de orígenes; k: path, v: solicitantes del path
  std::unordered_map<std::string,std::unordered_set<std::string>> origins;
  // Número de inputs del comando de FFMPEG
  int n_inputs = 0;

  /*
  Analiza el archivo YAML verificando la validez de los nodos de recursos y de rutina, creando los Streams correspondientes para cada entrada de dichos nodos (y obteniendo sus atributos).
  
  Después de crear c/Stream, lo registra, mediante su id, bajo la colección correspondiente (`recursos_multimedia` o `elementos_rutina`) y mediante un puntero a sí, bajo `elementos`.
  */
  bool loadFromYAML(YAML::Node &root){
    // Verifica nodo de Recursos
    YAML::Node recs = root["Recursos"];
    assertMapNode(recs);

    // Verifica nodo de Multimedia
    YAML::Node multis = recs["Multimedia"];
    assertMapNode(multis);

    // Verifica nodo de Rutina
    YAML::Node rut = recs["Rutina"];
    assertMapNode(rut);
    if (!rut.IsMap()) throw "Rutina debe ser un mapa";

    // Crea un Stream Multimedia p/c/entrada en el nodo Multimedia
    for (const auto& node : multis) {
      fetchIt(node.first, node.second, this, recursos_multimedia, nullptr, nullptr, n_inputs);
      n_inputs++;
    }

    // Crea un Stream afín a c/entrada de c/nodo independiente de la rutina
    for (const auto &node : rut) {
      fetchIt(node.first, node.second, this, elementos_rutina);
    }
  };

  /*
  Creando Splits, que solucionan la multidependencia en torno a un solo Stream; Estableciendo catálogo de orígenes de Streams a través de los paths de recursos multimedia (como key) y con el set de Streams dependientes (como value). Finalmente asociando cada Stream con su origen previo al montaje de cadena.
  */
  void adjList() {

    // Creando splits de Recursos
    for (const auto &_id : recursos_multimedia) {
      Multimedia* mtd = static_cast<Multimedia*>(elementos[_id]);

      if (!mtd) throw "Hay un error de referencia en alguna multimedia dentro de los elementos";
 
      SplitHandle(this, mtd->path, mtd->id);

      // Añadir Multimedia como dependiente de un path, en origins
      origins[mtd->path].emplace(mtd->id);
    }

    // Creando splits de Rutina
    for (const auto &_id : elementos_rutina) {
      Stream* elemento = elementos[_id];

      /* Obteniendo c/precedencia del elemento actual, registrando al elemento actual como requiriente en el split de c/precedencia (que se crea aquí de no existir)*/
      
      std::vector<std::string> pcd = elemento->getPrecedence();

      for (const auto &_iid:pcd) {
        SplitHandle(this, _iid, _id);
      }

      elemento->getOrigin();
    }
  };
  
  void montarComando() {
    
  };
};

/*Añadir a documentación:
ASV files de photoshop: An ASV file is an Adobe Photoshop Selective Color settings file. It contains color settings for CMYK (Cyan, magenta, yellow, and black) values presets that can be applied to raster images such as PNG and BMP. ASV files can be exported and saved for sharing with other users over the internet. These can be loaded in Adobe Photoshop through the Selective Color dialog by using the Image->Adjustments->Selective Color option. Once loaded, these presets can be modified as well using Adobe Photoshop. ASV files can be loaded using relative or absolute method.
*/

#endif