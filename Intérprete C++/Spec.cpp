#include "Spec.h"

// Claves de DAVS que un Spec puede sobreescribir
static const std::unordered_set<std::string> DAVS_KEYS = {
    "NCHANNELS","ACODEC","VCODEC","FPS","SAMPLERATE",
    "WIDTH","HEIGHT","COLORSPACE","CONTAINER","LUFS","BITRATE",
};

// ─────────────────────────────────────────────────────────────────────────
//  Spec::parse
// ─────────────────────────────────────────────────────────────────────────

void Spec::parse(const YAML::Node& n) {
    if (!n.IsMap())
        throw YAML::Exception(n.Mark(), "Cada Spec debe ser un mapa YAML");

    // id — obligatorio
    if (!n["id"].IsDefined() || n["id"].IsNull())
        throw YAML::Exception(n.Mark(), "Spec sin 'id'");
    id = n["id"].as<std::string>();

    // type — obligatorio
    if (!n["type"].IsDefined() || n["type"].IsNull())
        throw YAML::Exception(n.Mark(), "Spec \"" + id + "\" sin 'type'");
    type = n["type"].as<std::string>();
    if (type != "Video" && type != "Audio" && type != "AV")
        throw YAML::Exception(n["type"].Mark(),
            "Spec \"" + id + "\": type debe ser \"Video\", \"Audio\" o \"AV\"");

    // mappings — opcional (lista de ids de Streams)
    if (n["mappings"].IsDefined() && n["mappings"].IsSequence()) {
        for (const auto& item : n["mappings"])
            mappings.push_back(item.as<std::string>());
    }

    // Sobreescrituras de configuraciones A/V
    for (YAML::const_iterator it = n.begin(); it != n.end(); ++it) {
        std::string key = it->first.as<std::string>();
        if (key == "id" || key == "type" || key == "mappings") continue;
        if (DAVS_KEYS.count(key))
            OVS[key] = it->second.as<std::string>();
        // Claves desconocidas se ignoran (extensibilidad futura)
    }
}


// ─────────────────────────────────────────────────────────────────────────
//  SpecQueue::parse
// ─────────────────────────────────────────────────────────────────────────

void SpecQueue::parse(const YAML::Node& salidaNode) {
    if (!salidaNode.IsDefined() || salidaNode.IsNull()) return;

    if (!salidaNode.IsMap())
        throw YAML::Exception(salidaNode.Mark(), "El nodo 'Salidas' debe ser un mapa");

    const YAML::Node& specsNode = salidaNode["Specs"];
    if (!specsNode.IsDefined() || specsNode.IsNull()) return;

    if (!specsNode.IsSequence())
        throw YAML::Exception(specsNode.Mark(), "'Specs' debe ser una secuencia");

    for (const auto& specNode : specsNode) {
        Spec s;
        s.parse(specNode);
        // Verificar unicidad de id dentro de la cola
        for (const auto& existing : specs)
            if (existing.id == s.id)
                throw YAML::Exception(specNode.Mark(),
                    "ID de Spec duplicado: \"" + s.id + "\"");
        specs.push_back(std::move(s));
    }
}
