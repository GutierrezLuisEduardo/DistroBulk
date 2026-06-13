#ifndef STREAM_H
#define STREAM_H

#include "settings.h"
#include "VideoProject.h"

/*Stream*/
class Stream {
public:
  std::string id,i,f,entrance,walkout; // Propiedades de Stream
  Operations apply; // Operaciones aplicables al Stream
  std::string chain; // Cadena correspondiente al Stream
  VideoProject* vP; // Gestor del proyecto de video
  std::vector<std::string> origin_paths;

  Stream(VideoProject* vdpj) : vP(vdpj) {};

  // parse stream
  virtual void parse(const YAML::Node &n) {
    assertAssign(n, id, "id", 1);
    assertAssign(n, i, "i", 0);
    assertAssign(n, f, "f", 0);
    assertAssign(n, entrance, "entrance", 0);
    assertAssign(n, walkout, "walkout", 0);
    assertMapNodeKey(n, "apply");
    almacenarOperations(n);

    apply.id = id;
  };

  // Almacena operaciones recogidas del listado apply en el nodo
  void almacenarOperations (const YAML::Node &n) {
    std::string tmpAppl = n["apply"].as<std::string>();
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

  // Obtiene la precedencia directa del stream actual
  virtual std::vector<std::string> getPrecedence();

  /* Obtiene los paths de archivo de todo elemento multimedia de origen. Itera sobre toda la precedencia intentando encontrar todas las entradas en origins (sucederá cuando la precedencia directa es Multimedia). Para toda precedence sin entrada en origins, invocar recursivamente getOrigin, pasando en un set la id del elemento original/desencadenador y así hallar todo origin en común. */

  virtual std::vector<std::string> getOrigin() {
    std::vector<std::string> pcd = getPrecedence(); //precedencia
    Multimedia* aux;
    Stream* aux2;

    for (auto &_id : pcd) {
      aux = dynamic_cast<Multimedia*>(vP->elementos[_id]);
      if (aux) {
        // Si se halló un origen
        origin_paths.insert(origin_paths.end(), aux->path);
      } else {
        // Si no se halló un origen, hallarlo de manera recursiva
        aux2 = vP->elementos[_id];
        // Añadir a los origin path
        std::vector<std::string> vt(aux2->getOrigin());
        origin_paths = vt;
      }
    }
    return origin_paths;
  }
  
  // Monta la cadena de comando disponible hasta la aparición de este Stream
  virtual void montarCadena();
};

/*Stream Multimedia. Su precedencia es un archivo multimedia.*/
class Multimedia : public Stream {
public:
  std::string filetype, path;
  int index;

  // parse multimedia
  void parse(const YAML::Node &n) override {
    Stream::parse(n);
    assertAssign(n, filetype, "filetype", 1);
    assertAssign(n, path, "path", 1);
    apply.type = &OG;

    // Verifica unicidad de dependencia al archivo path multimedia
    if (vP->paths.emplace(path, index).second == false)
      throw "Dos recursos con el mismo path";

    // Registrando el path como un origen
    std::unordered_set<std::string> aux;
    vP->origins.emplace(path, aux);

    // Registrando a esta multimedia como dependiente de un origen
    vP->origins[path].emplace(id);
  };

  Multimedia(int n, VideoProject* vdpj) : index(n), Stream(vdpj) {};

  std::vector<std::string> getPrecedence() override {
    std::vector<std::string> aux;
    aux.insert(aux.end(), path);
    return aux;
  };

  std::vector<std::string> getOrigin() override {
    std::vector<std::string> aux;
    aux.insert(aux.end(), path);
    return aux;
  };

  void montarCadena() override {
    std::stringstream aux; 
    aux<<"["<<index<<":v]";
    aux<<"["<<index<<":a]";
  };
};


/*Stream simple de Etapa audiovisual. Su precedencia es el subject.*/
class Etapa : public Stream {
public:
  Stream* subject = nullptr;

  Etapa(Stream* s, VideoProject* vdpj) : subject(s), Stream(vdpj) {};
  Etapa(VideoProject* vdpj) : subject(nullptr), Stream(vdpj) {};

  // parse etapa
  void parse(const YAML::Node &n) override {
    Stream::parse(n);
    assertAssign(n, subject, "subject", 0);
    apply.type = &OG;
  };

  std::vector<std::string> getPrecedence() override {
    std::vector<std::string> aux;
    aux.insert(aux.end(), subject->id);
    return aux;
  };

  void montarCadena() override{
    std::stringstream aux; 

    aux<<"["<<subject->id<<id<<"v]"; // video map in
    aux<<apply.makeItHappen();// video operation chain
    aux<<"["<<id<<"v]"; // video map out
    
    aux<<"["<<subject->id<<id<<"a]"; // audio map in
        // audio operation chain
    aux<<"["<<id<<"v]"; // audio map out
  };
};


/*Stream Contenedor de otros Streams*/
class ContainerStream  : public Stream {
public:
  ContainerStream(VideoProject* vdpj) : Stream(vdpj) {};

  // Recursive retrieve of Stream entities
  virtual void parsechild(const YAML::Node &n, Stream* sj=nullptr,
    CompStream* cs=nullptr){
    for (const auto &nn : n) {
      fetchIt(nn.first, nn.second, vP, vP->elementos_rutina, sj, cs);
    }
  };

  void parse(const YAML::Node &n) override {
    if (n.size()<2) throw "Debe tener al menos dos Streams";
    Stream::parse(n);
    parsechild(n, this);
  };
};


/*Stream de Segmentación narrativa. Contenedor. Su precedencia es el subject.*/
class Segmento : public ContainerStream {
public:
  Stream* subject;
  Segmento(VideoProject* vdpj) : ContainerStream(vdpj) {};

  void parse(const YAML::Node &n) override {
    ContainerStream::parse(n);
    if (!n["subject"].IsDefined()) throw YAML::Exception(
        n["subject"].Mark(),"No hay un subject en Segmento");

    std::string sj_id = n["subject"].as<std::string>();

    if (vP->elementos.count(sj_id)>0) subject = vP->elementos[sj_id];
    else throw "Subject de Segmento no encontrado";

    apply.type = &OG;
  };

  std::vector<std::string> getPrecedence() override {
    std::vector<std::string> aux;
    aux.insert(aux.end(), subject->id);
    return aux;
  };
};


/*Stream de composición. Contenedor. Su precedencia son sus
inputs.*/
class CompStream : public ContainerStream {
public:
  std::vector<std::string> inputs;

  CompStream(VideoProject* vdpj) : ContainerStream(vdpj) {};

  std::vector<std::string> getPrecedence() override {
    return inputs;
  };
};


/*Stream de composición espacial.*/
class Disposal : public CompStream {
public:  
  Disposal(VideoProject* vdpj) : CompStream(vdpj) {};

  void parse(const YAML::Node &n) override {
    if (n.size()<2) throw "Debe tener al menos dos Streams";
    Stream::parse(n);

    parsechild(n, nullptr, this);
    
    apply.type = &OD;
  };
};


/*Stream de composición de capa.*/
class Mask : public CompStream {
public:
  Mask(VideoProject* vdpj) : CompStream(vdpj) {};
  Stream* masksrc;
  void parse(const YAML::Node &n) override {
    if (n.size()<2) throw "Debe tener al menos dos Streams";
    Stream::parse(n);

    parsechild(n, nullptr, this);

    std::string msk_id = n["masksrc"].as<std::string>();

    if (vP->elementos.count(msk_id)>0) masksrc = vP->elementos[msk_id];
    else throw "masksrc no encontrado";
    inputs.insert(inputs.end(), masksrc->id);
    apply.type = &OM;
  };
};

#endif