#ifndef SPEC_H
#define SPEC_H

#include <string>
#include <unordered_map>
#include <vector>
#include <yaml-cpp/yaml.h>
#include "Settings.h"

/*
 * Spec
 * ====
 * Representa una especificación de salida del RCY.
 * Sobreescribe las entradas de DAVS que declare explícitamente.
 *
 * Campos del RCY:
 *   id        – identificador único del Spec.
 *   type      – "Video" | "Audio" | "AV"
 *   mappings  – lista de ids de Streams a mapear como outputs.
 *   [claves de DAVS opcionales]: WIDTH, HEIGHT, FPS, etc.
 */
struct Spec {
    std::string id;
    std::string type;                                  // "Video" | "Audio" | "AV"
    std::vector<std::string> mappings;                 // ids a mapear como -map
    std::unordered_map<std::string, std::string> OVS; // copia de DAVS, con overrides

    Spec() : OVS(DAVS) {}   // inicia con los defaults

    /*
     * parse()
     * -------
     * Lee un nodo YAML de Spec, copia DAVS en OVS y aplica las
     * sobreescrituras declaradas en el nodo.
     * Lanza YAML::Exception si id o type están ausentes.
     */
    void parse(const YAML::Node& n);
};


/*
 * SpecQueue
 * =========
 * Cola ordenada de Specs, en el orden de declaración del RCY.
 * El módulo de montaje itera sobre ella para generar las n cadenas
 * finales (una por Spec).
 */
struct SpecQueue {
    std::vector<Spec> specs;

    /*
     * parse()
     * -------
     * Lee el nodo "Salidas" del RCY y construye la cola de Specs.
     * Si no hay nodo "Salidas" o está vacío, la cola queda vacía
     * (el módulo de montaje usará un único Spec con DAVS por defecto).
     */
    void parse(const YAML::Node& salidaNode);

    bool empty() const { return specs.empty(); }
    size_t size() const { return specs.size(); }
    const Spec& operator[](size_t i) const { return specs[i]; }
};

#endif // SPEC_H
