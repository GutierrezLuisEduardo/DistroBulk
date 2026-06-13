#ifndef UTILS_H
#define UTILS_H

#include "settings.h"
#include "Stream.h"

/*struct Interfaz {
  void lanzarGUI();
};*/

struct Operations{
  std::string id;
  std::vector<std::string> sequence = {"null"};
  std::unordered_set<std::string> *type = nullptr;

  std::string makeItHappen(){
    std::string aux;
    std::stringstream ss;

    for (auto &operation:sequence){
      if (type->find(operation) == type->end())
        throw "No existe '" + operation + "' para este tipo de Stream";
    }

      // Llamar interfaz para cada operación

    ss>>aux;
    return aux;
  };
};


struct Split {
  std::string input_id;
  std::set<std::string> outputs;
  std::string splitchain;

  Split (std::string i, std::set<std::string> o) : input_id(i), outputs(o) {};

  void calculateSplit() {
    splitchain = calculate4these(outputs);
  }

  std::string calculate4these(std::set<std::string>& st) {
    std::string aux;
    std::stringstream ss;

    ss<<"["<<input_id<<"v]split="<<st.size();
    for (auto &op : st) ss<<"["<<input_id<<op<<"v]";
    ss<<";";

    ss<<"["<<input_id<<"a]split="<<st.size();
    for (auto &op : st) ss<<"["<<input_id<<op<<"a]";
    ss<<";"; ss>>aux;

    return aux;
  };
};

/*
Retorna un puntero a Stream de un subtipo de stream.
Ej: puntero a Stream de Segmento si `fn` era un nodo de Segmento. 
`fn`: primero del par de un nodo 
`vP`: proyecto gestor
`sj`: subject a propagar
*/
Stream* YAMLtoStream(const YAML::Node& fn, VideoProject* vP, Stream* sj = nullptr, int n_inputs = 0) {
  std::string t = fn.as<std::string>();
  Stream* aux;
  if (t == "Etapa") aux = new Etapa(sj, vP);
  if (t == "Disposal") aux = new Disposal(vP);
  if (t == "Mask") aux = new Mask(vP);
  if (t == "Segmento") aux = new Segmento(vP);
  if (t == "Multimedia") aux = new Multimedia(n_inputs, vP);
  return aux;
};

/*
Parseo de Nodo YAML
`fn`: primer nodo del pair kv
`sn`: segundo nodo del pair kv
`vP`: proyecto gestor
`sj`: subject a propagar
`cs`: stream de composición contenedor del stream a parsear
`collection`: colección de ids a la que pertenece el stream a parsear 
*/
void fetchIt(const YAML::Node& fn, const YAML::Node& sn, VideoProject* vP, std::vector<std::string>& collection, Stream* sj=nullptr, CompStream* cs = nullptr, int n_inputs = 0) {
  // Creación del Stream y su parseo genérico
  Stream* elemento = YAMLtoStream(fn, vP, sj);
  elemento->parse(sn);
  collection.push_back(elemento->id);
  vP->elementos.emplace(elemento->id, elemento);

  if (cs) cs->inputs.insert(cs->inputs.end(), elemento->id);
};

void SplitHandle(VideoProject* vP, const std::string& i1, const std::string& i2){  
  if (vP->splits.count(i1)>0) {  
  Split* sp = new Split(i1, {i2});
  sp->calculateSplit(); 
  vP->splits.emplace(i1, sp);
  } else {
    vP->splits[i1]->outputs.emplace(i2);
    vP->splits[i1]->calculateSplit();
  }
};

// Verifica que una entrada dada esté disponible en un nodo dado
void assertMapNodeKey(const YAML::Node &sN, std::string k) {
  if (!sN[k].IsDefined()) throw YAML::Exception(
    sN.Mark(), "No hay "+k);
};

// Verifica que nodo dado esté disponible
void assertMapNode(const YAML::Node &sN) {
  if (!sN.IsDefined()) throw YAML::Exception(
    sN.Mark(), "No hay nodo " + sN.as<std::string>());
};

/*### USAR SÓLO CON TIPOS NATIVOS O PARA SOBRECARGADOS DE >>
`n`: YAML node
`var`: Assignation variable
`tE`: throw Exception when undefined 
`k`: info*/
template <typename T>
void assertAssign(const YAML::Node &n, T &var, std::string k, bool tE=false) {
    if (tE && !n[k].IsDefined()) {
      throw YAML::Exception(n[k].Mark(), "'"+k+"' faltante.");
      }
    else if (!n[k].IsDefined()) {
      var = var;
      return;
    }
    var = n[k].as<T>();
}

#endif