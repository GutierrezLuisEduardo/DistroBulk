#ifndef LOADER_H
#define LOADER_H

#include <string>
#include <unordered_set>
#include <yaml-cpp/yaml.h>
#include "VideoProject.h"
#include "Spec.h"
#include "Stream.h"

/*
 * Loader — Módulo de Carga y Parseo de RCY
 * ==========================================
 *
 * Responsabilidades (según arquitectura del intérprete):
 *   1. Cargar el archivo YAML y el catálogo JSON de operaciones.
 *   2. Validar la estructura del RCY, unicidad de ids y existencia de paths.
 *   3. Instanciar todos los Spec en una SpecQueue.
 *   4. Instanciar todos los Streams (Multimedia primero, luego Rutina)
 *      manteniendo el orden de declaración y registrándolos en VideoProject.
 *   5. Resolver referencias cruzadas:
 *      - subject de Etapa y Segmento.
 *      - masksrc de Mask.
 *      - master_clip de Disposal y Mask.
 *      - Herencia de subject / i / f desde Segmento a Etapas hijas.
 *   6. Validar operaciones de `apply` contra el catálogo cargado.
 *
 * Uso:
 *   Loader loader;
 *   loader.load("mi_rutina.yaml", "catalogo/operaciones.json");
 *   // Acceder a los resultados:
 *   VideoProject& vp  = loader.getProject();
 *   SpecQueue&    sqs = loader.getSpecs();
 */
class Loader {
public:
    Loader() = default;

    /*
     * load()
     * ------
     * Punto de entrada principal. Orquesta todos los pasos del módulo.
     * Lanza std::runtime_error o YAML::Exception ante cualquier error.
     */
    void load(const std::string& rcyPath, const std::string& catalogPath);

    VideoProject& getProject() { return vp; }
    SpecQueue&    getSpecs()   { return specs; }

private:
    VideoProject vp;
    SpecQueue    specs;

    // Catálogo de operaciones válidas (nombres, leídos del JSON)
    std::unordered_set<std::string> catalog;

    // ── Pasos del módulo ────────────────────────────────────────────────────

    // 1. Carga el catálogo JSON y llena `catalog`
    void loadCatalog(const std::string& catalogPath);

    // 2. Valida nodos raíz obligatorios del YAML
    void validateRoot(const YAML::Node& root);

    // 3. Parsea el nodo "Salidas" → SpecQueue
    void parseSpecs(const YAML::Node& root);

    // 3b. Parsea el nodo "Metadatos" → VideoProject.metadatosGlobal/Fields
    // (CORRECCIÓN: el nodo `Metadatos` se ignoraba por completo).
    void parseMetadatos(const YAML::Node& root);

    // 4. Parsea el nodo "Recursos/Multimedia" → instancia Multimedia
    void parseRecursos(const YAML::Node& root);

    // 5. Parsea el nodo "Rutina" → instancia Streams de manera recursiva
    void parseRutina(const YAML::Node& root);

    // 6. Resuelve referencias cruzadas (subjects, masksrc, master_clip)
    void resolveReferences();

    // 7. Valida apply de todos los Streams contra el catálogo
    void validateApply();

    // ── Auxiliares recursivos ───────────────────────────────────────────────

    /*
     * parseStreamNode()
     * -----------------
     * Determina el tipo de Stream de un par clave-valor del YAML,
     * lo instancia, lo parsea y lo registra en VideoProject.
     * Se llama recursivamente para hijos de Segmento, Disposal y Mask.
     *
     * @param typeNode   Nodo con el nombre del tipo ("Etapa", "Segmento", etc.)
     * @param dataNode   Nodo con los datos del Stream (mapa YAML)
     * @param parentSeg  Segmento contenedor (nullptr si es nivel raíz)
     * @param parentComp CompStream contenedor (nullptr si no aplica)
     */
    void parseStreamNode(const YAML::Node& typeNode,
                         const YAML::Node& dataNode,
                         Segmento*    parentSeg  = nullptr,
                         CompStream*  parentComp = nullptr);

    /*
     * parseChildren()
     * ---------------
     * Itera sobre los pares clave-valor de un nodo contenedor
     * (Segmento, Disposal o Mask) y parsea recursivamente sus hijos.
     */
    void parseChildren(const YAML::Node& containerNode,
                       Segmento*   parentSeg,
                       CompStream* parentComp);

    /*
     * resolveSubjectsInSegmento()
     * ---------------------------
     * Aplica la herencia de subject / i / f a las Etapas contenidas
     * (directa o indirectamente) por el Segmento dado.
     */
    void resolveSubjectsInSegmento(Segmento* seg);

    /*
     * resolveCompStreamRefs()
     * -----------------------
     * Resuelve master_clip y (para Mask) masksrc.
     */
    void resolveCompStreamRefs(CompStream* cs);
};

#endif // LOADER_H
