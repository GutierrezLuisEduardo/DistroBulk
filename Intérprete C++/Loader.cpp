#include "Loader.h"
#include "Stream.h"
#include <fstream>
#include <stdexcept>
#include <filesystem>

// JSON — usa nlohmann/json (header-only)
#include "nlohmann/json.hpp"
using json = nlohmann::json;

// ═══════════════════════════════════════════════════════════════════════════
//  load()  — orquestador principal
// ═══════════════════════════════════════════════════════════════════════════

void Loader::load(const std::string& rcyPath, const std::string& catalogPath) {

    // ── 0. Verificar existencia de archivos ─────────────────────────────────
    if (!std::filesystem::exists(rcyPath))
        throw std::runtime_error("Archivo RCY no encontrado: \"" + rcyPath + "\"");
    if (!std::filesystem::exists(catalogPath))
        throw std::runtime_error("Catálogo no encontrado: \"" + catalogPath + "\"");

    // ── 1. Cargar catálogo de operaciones ───────────────────────────────────
    loadCatalog(catalogPath);

    // ── 2. Cargar y validar el YAML ─────────────────────────────────────────
    YAML::Node root = YAML::LoadFile(rcyPath);
    validateRoot(root);

    // ── 3. Parsear Salidas → SpecQueue ──────────────────────────────────────
    parseSpecs(root);

    // ── 3b. Parsear Metadatos (CORRECCIÓN: nodo antes ignorado) ─────────────
    parseMetadatos(root);

    // ── 4. Parsear Recursos/Multimedia ──────────────────────────────────────
    parseRecursos(root);

    // ── 5. Parsear Rutina ───────────────────────────────────────────────────
    parseRutina(root);

    // ── 6. Resolver referencias cruzadas ───────────────────────────────────
    resolveReferences();

    // ── 7. Validar apply contra el catálogo ────────────────────────────────
    validateApply();
}


// ═══════════════════════════════════════════════════════════════════════════
//  Paso 1 — loadCatalog
// ═══════════════════════════════════════════════════════════════════════════

void Loader::loadCatalog(const std::string& catalogPath) {
    std::ifstream f(catalogPath);
    if (!f.is_open())
        throw std::runtime_error("No se pudo abrir el catálogo: \"" + catalogPath + "\"");

    json j;
    try { f >> j; }
    catch (const json::parse_error& e) {
        throw std::runtime_error("Error al parsear el catálogo JSON: " +
            std::string(e.what()));
    }

    if (!j.is_object())
        throw std::runtime_error("El catálogo JSON debe ser un objeto en la raíz");

    // Cada clave de nivel raíz es una operación registrada
    for (auto& [key, _] : j.items())
        catalog.insert(key);

    if (catalog.empty())
        throw std::runtime_error("El catálogo de operaciones está vacío");
}


// ═══════════════════════════════════════════════════════════════════════════
//  Paso 2 — validateRoot
// ═══════════════════════════════════════════════════════════════════════════

void Loader::validateRoot(const YAML::Node& root) {
    if (!root.IsMap())
        throw YAML::Exception(root.Mark(), "El RCY debe ser un mapa YAML en la raíz");

    // "Recursos" y "Rutina" son obligatorios
    if (!root["Recursos"].IsDefined())
        throw YAML::Exception(root.Mark(), "Falta el nodo 'Recursos' en el RCY");
    if (!root["Rutina"].IsDefined())
        throw YAML::Exception(root.Mark(), "Falta el nodo 'Rutina' en el RCY");

    const YAML::Node& recs = root["Recursos"];
    if (!recs.IsMap())
        throw YAML::Exception(recs.Mark(), "'Recursos' debe ser un mapa");

    if (!recs["Multimedia"].IsDefined())
        throw YAML::Exception(recs.Mark(), "Falta 'Multimedia' dentro de 'Recursos'");
    if (!recs["Multimedia"].IsSequence())
        throw YAML::Exception(recs["Multimedia"].Mark(), "'Multimedia' debe ser una secuencia");
    if (recs["Multimedia"].size() == 0)
        throw YAML::Exception(recs["Multimedia"].Mark(), "'Multimedia' no puede estar vacío");

    const YAML::Node& rut = root["Rutina"];
    if (!rut.IsMap())
        throw YAML::Exception(rut.Mark(), "'Rutina' debe ser un mapa");
}


// ═══════════════════════════════════════════════════════════════════════════
//  Paso 3 — parseSpecs
// ═══════════════════════════════════════════════════════════════════════════

void Loader::parseSpecs(const YAML::Node& root) {
    specs.parse(root["Salidas"]); // tolera nodo ausente → queue vacía
}


// ═══════════════════════════════════════════════════════════════════════════
//  Paso 3b — parseMetadatos
// ═══════════════════════════════════════════════════════════════════════════
//
// CORRECCIÓN: no existía ninguna clase ni parseo de `Metadatos`. La clave
// `Global` (si presente) son argumentos [global] de FFMPEG; el resto de
// claves del nodo se vuelcan a flags `-metadata clave=valor` por salida
// (ver ChainBuilder::buildFinalCommands).

void Loader::parseMetadatos(const YAML::Node& root) {
    const YAML::Node& meta = root["Metadatos"];
    if (!meta.IsDefined() || meta.IsNull()) return; // nodo opcional

    if (!meta.IsMap())
        throw YAML::Exception(meta.Mark(), "'Metadatos' debe ser un mapa");

    for (const auto& pair : meta) {
        const std::string key = pair.first.as<std::string>();
        const std::string val = pair.second.IsNull() ? "" : pair.second.as<std::string>();

        if (key == "Global")
            vp.metadatosGlobal = val;
        else
            vp.metadatosFields[key] = val;
    }
}


// ═══════════════════════════════════════════════════════════════════════════
//  Paso 4 — parseRecursos
// ═══════════════════════════════════════════════════════════════════════════

void Loader::parseRecursos(const YAML::Node& root) {
    const YAML::Node& multis = root["Recursos"]["Multimedia"];

    for (const auto& entry : multis) {
        // Cada entrada de Multimedia es un mapa con sus atributos
        if (!entry.IsMap())
            throw YAML::Exception(entry.Mark(),
                "Cada entrada de 'Multimedia' debe ser un mapa");

        int idx = vp.n_inputs; // índice que tendrá este Multimedia
        auto* mm = new Multimedia(&vp, idx);
        mm->parse(entry);
        // registrarStream también verifica unicidad de id
        vp.registrarStream(mm, vp.recursos_multimedia);
    }
}


// ═══════════════════════════════════════════════════════════════════════════
//  Paso 5 — parseRutina
// ═══════════════════════════════════════════════════════════════════════════

void Loader::parseRutina(const YAML::Node& root) {
    const YAML::Node& rut = root["Rutina"];

    // El nodo Rutina es un mapa cuyos pares son:
    //   clave  = tipo de Stream ("Segmento", "Etapa", "Disposal", "Mask")
    //   valor  = secuencia de Streams de ese tipo
    //
    // Ejemplo:
    //   Rutina:
    //     Segmento:
    //       - id: "Intro"
    //         ...
    //     Etapa:
    //       - id: "FinalEtapa"
    //         ...

    for (const auto& pair : rut) {
        const YAML::Node& typeNode = pair.first;
        const YAML::Node& seqNode  = pair.second;

        if (!seqNode.IsSequence())
            throw YAML::Exception(seqNode.Mark(),
                "Los Streams de Rutina deben declararse como secuencias");

        for (const auto& dataNode : seqNode)
            parseStreamNode(typeNode, dataNode, nullptr, nullptr);
    }
}


// ═══════════════════════════════════════════════════════════════════════════
//  parseStreamNode  (recursivo)
// ═══════════════════════════════════════════════════════════════════════════

void Loader::parseStreamNode(const YAML::Node& typeNode,
                              const YAML::Node& dataNode,
                              Segmento*    parentSeg,
                              CompStream*  parentComp)
{
    if (!dataNode.IsMap())
        throw YAML::Exception(dataNode.Mark(), "Stream debe ser un mapa YAML");

    std::string typeName = typeNode.as<std::string>();
    Stream* s = nullptr;

    if (typeName == "Etapa") {
        auto* etapa = new Etapa(&vp);
        etapa->parse(dataNode);
        s = etapa;
    }
    else if (typeName == "Segmento") {
        auto* seg = new Segmento(&vp);
        seg->parse(dataNode);
        // Parsear hijos del Segmento recursivamente
        parseChildren(dataNode, seg, nullptr);
        s = seg;
    }
    else if (typeName == "Disposal") {
        auto* disp = new Disposal(&vp);
        disp->parse(dataNode);
        // Los hijos se registran en disp->inputs
        parseChildren(dataNode, parentSeg, disp);
        if (disp->inputs.size() < 2)
            throw YAML::Exception(dataNode.Mark(),
                "Disposal \"" + disp->id + "\" debe tener mínimo dos Streams hijos");
        s = disp;
    }
    else if (typeName == "Mask") {
        auto* mask = new Mask(&vp);
        mask->parse(dataNode);
        // Los hijos se registran en mask->inputs
        parseChildren(dataNode, parentSeg, mask);
        if (mask->inputs.size() < 2)
            throw YAML::Exception(dataNode.Mark(),
                "Mask \"" + mask->id + "\" debe tener mínimo dos Streams hijos");
        s = mask;
    }
    else {
        throw YAML::Exception(typeNode.Mark(),
            "Tipo de Stream desconocido: \"" + typeName + "\"");
    }

    // Registrar en VideoProject (detecta ids duplicados)
    vp.registrarStream(s, vp.elementos_rutina);

    // Si hay un contenedor CompStream, añadir el id a sus inputs
    if (parentComp)
        parentComp->inputs.push_back(s->id);

    // Si hay un Segmento padre, añadir el id a su contenido
    if (parentSeg)
        parentSeg->contenido.push_back(s->id);
}


// ═══════════════════════════════════════════════════════════════════════════
//  parseChildren  (recursivo)
// ═══════════════════════════════════════════════════════════════════════════

void Loader::parseChildren(const YAML::Node& containerNode,
                            Segmento*   parentSeg,
                            CompStream* parentComp)
{
    // Los Streams propios del contenedor (id, apply, etc.) están en el mismo mapa;
    // los hijos son entradas cuya clave es un tipo de Stream conocido.
    static const std::unordered_set<std::string> STREAM_TYPES =
        {"Etapa","Segmento","Disposal","Mask"};

    for (const auto& pair : containerNode) {
        std::string key = pair.first.as<std::string>();
        if (STREAM_TYPES.find(key) == STREAM_TYPES.end()) continue;

        const YAML::Node& seqNode = pair.second;
        if (!seqNode.IsSequence())
            throw YAML::Exception(seqNode.Mark(),
                "Los Streams hijos deben declararse como secuencia (clave: \"" + key + "\")");

        for (const auto& dataNode : seqNode)
            parseStreamNode(pair.first, dataNode, parentSeg, parentComp);
    }
}


// ═══════════════════════════════════════════════════════════════════════════
//  Paso 6 — resolveReferences
// ═══════════════════════════════════════════════════════════════════════════

void Loader::resolveReferences() {

    // ── 6a. Resolver subjects de Segmentos ──────────────────────────────────
    for (const auto& id : vp.elementos_rutina) {
        Stream* s = vp.elementos.at(id);
        if (auto* seg = dynamic_cast<Segmento*>(s)) {
            seg->subject = vp.getStream(seg->rawSubjectId);
            // Propagar subject a Etapas hijas sin subject propio
            resolveSubjectsInSegmento(seg);
        }
    }

    // ── 6b. Resolver subjects de Etapas con subject propio ─────────────────
    for (const auto& id : vp.elementos_rutina) {
        Stream* s = vp.elementos.at(id);
        if (auto* etapa = dynamic_cast<Etapa*>(s)) {
            if (!etapa->subject && !etapa->rawSubjectId.empty())
                etapa->resolveSubject(etapa->rawSubjectId);
            if (!etapa->subject)
                throw std::runtime_error(
                    "Etapa \"" + etapa->id + "\" sin subject propio ni heredado");
        }
    }

    // ── 6c. Resolver masksrc y master_clip de CompStreams ───────────────────
    for (const auto& id : vp.elementos_rutina) {
        Stream* s = vp.elementos.at(id);
        if (auto* cs = dynamic_cast<CompStream*>(s))
            resolveCompStreamRefs(cs);
    }
}

void Loader::resolveSubjectsInSegmento(Segmento* seg) {
    for (const auto& childId : seg->contenido) {
        Stream* child = vp.elementos.at(childId);

        if (auto* etapa = dynamic_cast<Etapa*>(child)) {
            if (etapa->rawSubjectId.empty()) {
                // Hereda subject del Segmento
                etapa->subject = seg->subject;
                // Hereda i / f si no los tiene
                if (etapa->i.empty()) etapa->i = seg->i;
                if (etapa->f.empty()) etapa->f = seg->f;
            }
        }
        // Si el hijo es otro Segmento, resolver recursivamente
        else if (auto* childSeg = dynamic_cast<Segmento*>(child)) {
            childSeg->subject = vp.getStream(childSeg->rawSubjectId);
            resolveSubjectsInSegmento(childSeg);
        }
    }
}

void Loader::resolveCompStreamRefs(CompStream* cs) {
    // master_clip (opcional)
    if (!cs->rawMasterClipId.empty())
        cs->master_clip = vp.getStream(cs->rawMasterClipId);

    // masksrc (sólo para Mask, obligatorio)
    if (auto* mask = dynamic_cast<Mask*>(cs)) {
        mask->masksrc = vp.getStream(mask->rawMasksrcId);
        // Verificar que masksrc sea un Multimedia
        if (!vp.esMultimedia(mask->rawMasksrcId))
            throw std::runtime_error(
                "Mask \"" + mask->id + "\": masksrc \"" +
                mask->rawMasksrcId + "\" debe ser un Multimedia");
    }

    // Validar keep_audio: todos los ids deben existir y ser hijos del CompStream
    for (const auto& kaId : cs->keep_audio) {
        bool esHijo = false;
        for (const auto& inp : cs->inputs)
            if (inp == kaId) { esHijo = true; break; }
        if (!esHijo)
            throw std::runtime_error(
                "keep_audio en \"" + cs->id + "\": \"" + kaId +
                "\" no es un Stream contenido");
        vp.getStream(kaId); // lanza si no existe
    }
}


// ═══════════════════════════════════════════════════════════════════════════
//  Paso 7 — validateApply
// ═══════════════════════════════════════════════════════════════════════════

void Loader::validateApply() {
    for (const auto& [id, s] : vp.elementos)
        s->apply.validate(catalog);
}
