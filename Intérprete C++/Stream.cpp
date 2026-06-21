#include "Stream.h"
#include "VideoProject.h"
#include <regex>
#include <sstream>
#include <stdexcept>

// ═══════════════════════════════════════════════════════════════════════════
//  Helpers locales
// ═══════════════════════════════════════════════════════════════════════════

static std::string nodeStr(const YAML::Node& n, const std::string& key,
                           bool required = false)
{
    if (!n[key].IsDefined() || n[key].IsNull()) {
        if (required)
            throw YAML::Exception(n.Mark(), "Campo obligatorio ausente: \"" + key + "\"");
        return {};
    }
    return n[key].as<std::string>();
}

// ═══════════════════════════════════════════════════════════════════════════
//  Operations::validate
// ═══════════════════════════════════════════════════════════════════════════

void Operations::validate(const std::unordered_set<std::string>& catalog) const {
    for (const auto& op : sequence) {
        if (op == "null") continue;
        if (catalog.find(op) == catalog.end())
            throw std::runtime_error("Operación no en catálogo: \"" + op + "\"");
        if (validSet && validSet->find(op) == validSet->end())
            throw std::runtime_error("Operación \"" + op +
                "\" no es válida para este tipo de Stream");
    }
}

// ═══════════════════════════════════════════════════════════════════════════
//  Stream (base)
// ═══════════════════════════════════════════════════════════════════════════

void Stream::validateId(const std::string& id, const YAML::Mark& mark) {
    if (id.empty())
        throw YAML::Exception(mark, "El campo 'id' no puede estar vacío");
    static const std::regex rgx("[A-Za-z0-9]+");
    if (!std::regex_match(id, rgx))
        throw YAML::Exception(mark, "id inválido (sólo [A-Za-z0-9]): \"" + id + "\"");
}

void Stream::parseApply(const YAML::Node& n) {
    std::string raw = nodeStr(n, "apply");
    if (raw.empty()) {
        apply.sequence = {"null"};
        return;
    }

    apply.sequence.clear();
    std::stringstream ss(raw);
    std::string term;
    while (std::getline(ss, term, ',')) {
        // Eliminar espacios
        term.erase(std::remove_if(term.begin(), term.end(), ::isspace), term.end());
        if (!term.empty()) apply.sequence.push_back(term);
    }
    if (apply.sequence.empty()) apply.sequence = {"null"};
}

void Stream::parse(const YAML::Node& n) {
    // id: obligatorio
    id = nodeStr(n, "id", /*required=*/true);
    validateId(id, n["id"].Mark());

    // rangos opcionales (cadena vacía = no especificado)
    i        = nodeStr(n, "i");
    f        = nodeStr(n, "f");
    entrance = nodeStr(n, "entrance");
    walkout  = nodeStr(n, "walkout");

    parseApply(n);
}

// ═══════════════════════════════════════════════════════════════════════════
//  Multimedia
// ═══════════════════════════════════════════════════════════════════════════

void Multimedia::parse(const YAML::Node& n) {
    Stream::parse(n);

    filetype = nodeStr(n, "filetype", true);
    // Validar filetype
    if (filetype != "audio" && filetype != "imagen" && filetype != "video")
        throw YAML::Exception(n["filetype"].Mark(),
            "filetype debe ser \"audio\", \"imagen\" o \"video\"");

    path  = nodeStr(n, "path", true);
    // Registrar path en VideoProject (detecta duplicados y asigna índice)
    index = vP->registrarPath(path);

    // CORRECCIÓN: input_opts no se parseaba en ningún punto.
    input_opts = nodeStr(n, "input_opts");

    // Multimedia acepta operaciones generales (mismas que Etapa)
    apply.validSet = &OG;
}

// ═══════════════════════════════════════════════════════════════════════════
//  Etapa
// ═══════════════════════════════════════════════════════════════════════════

void Etapa::parse(const YAML::Node& n) {
    Stream::parse(n);

    // subject puede estar ausente si la Etapa está dentro de un Segmento
    // (se resolverá más tarde en Loader::resolveSubjects)
    rawSubjectId = nodeStr(n, "subject");

    apply.validSet = &OG;
}

void Etapa::resolveSubject(const std::string& subjectId) {
    rawSubjectId = subjectId;
    subject = vP->getStream(subjectId); // lanza si no existe
}

// ═══════════════════════════════════════════════════════════════════════════
//  Segmento
// ═══════════════════════════════════════════════════════════════════════════

void Segmento::parse(const YAML::Node& n) {
    Stream::parse(n);

    rawSubjectId = nodeStr(n, "subject", true);

    // Los hijos se parsean en el Loader (parseo recursivo de Rutina)
    apply.validSet = &OG;
}

// ═══════════════════════════════════════════════════════════════════════════
//  Disposal
// ═══════════════════════════════════════════════════════════════════════════

void Disposal::parse(const YAML::Node& n) {
    Stream::parse(n);

    // Validar: exactamente una operación de tipo OD
    if (apply.sequence.size() != 1)
        throw YAML::Exception(n.Mark(),
            "Disposal \"" + id + "\": apply debe tener exactamente una operación");
    if (OD.find(apply.sequence[0]) == OD.end())
        throw YAML::Exception(n.Mark(),
            "Disposal \"" + id + "\": la operación en apply debe ser de tipo Disposal");

    apply.validSet = &OD;

    // master_clip (opcional)
    rawMasterClipId = nodeStr(n, "master_clip");

    // keep_audio (opcional)
    if (n["keep_audio"].IsDefined() && n["keep_audio"].IsSequence()) {
        for (const auto& item : n["keep_audio"])
            keep_audio.push_back(item.as<std::string>());
    }
    // Los hijos (inputs) se parsean en el Loader
}

// ═══════════════════════════════════════════════════════════════════════════
//  Mask
// ═══════════════════════════════════════════════════════════════════════════

void Mask::parse(const YAML::Node& n) {
    Stream::parse(n);

    // masksrc obligatorio
    rawMasksrcId = nodeStr(n, "masksrc", true);

    // Validar: exactamente una operación de tipo OM
    if (apply.sequence.size() != 1)
        throw YAML::Exception(n.Mark(),
            "Mask \"" + id + "\": apply debe tener exactamente una operación");
    if (OM.find(apply.sequence[0]) == OM.end())
        throw YAML::Exception(n.Mark(),
            "Mask \"" + id + "\": la operación en apply debe ser de tipo Mask");

    apply.validSet = &OM;

    // master_clip y keep_audio (igual que Disposal)
    rawMasterClipId = nodeStr(n, "master_clip");

    if (n["keep_audio"].IsDefined() && n["keep_audio"].IsSequence()) {
        for (const auto& item : n["keep_audio"])
            keep_audio.push_back(item.as<std::string>());
    }
    // Los hijos (inputs) y masksrc se resuelven en el Loader
}
