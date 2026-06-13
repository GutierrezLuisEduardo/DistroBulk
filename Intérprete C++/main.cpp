#include <yaml-cpp/yaml.h>
#include "metadatos.h"
#include "salidas.h"
#include "recursos.h"
#include "exceptions.h"
#include "settings.h"

/* #################
COMPILAR: g++ main.cpp -lyaml-cpp
##################*/
int main(){
    // Cargar la rutina
    YAML::Node RUTINA = YAML::LoadFile("./prueba.yaml");
    // Cargar los presets de salida
    Salidas PS;
    if (!RUTINA["Salidas"].IsDefined()) throw YAML::Exception(
        RUTINA.Mark(), "No hay Salidas"); 
    else PS = RUTINA["Salidas"].as<Salidas>();
    // Cargar Recursos
    Recursos RS;
    if (!RUTINA["Recursos"].IsDefined()) throw YAML::Exception(
        RUTINA.Mark(),"No hay Recursos"); 
    else RS = RUTINA["Recursos"].as<Recursos>();
    // Normalizar Recursos
     
    // Cargar Rutina
    Rutina RT = Rutina(RS);
    // Aplicar operaciones de streams
     
    return 0;
}