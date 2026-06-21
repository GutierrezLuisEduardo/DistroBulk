#include "PreviewBridge.h"
#include "Settings.h"
#include "VideoProject.h"

#include <stdexcept>
#include <unordered_set>

#include <fstream>
#include <cstdio>

// ── Dependencia JSON (misma que usa Loader) ─────────────────────────────────
#include "nlohmann/json.hpp"
using json = nlohmann::json;

// ── Helpers de tipo de Stream ────────────────────────────────────────────────
// (evitan incluir dynamic_cast en múltiples sitios)
static std::string streamTypeName(const Stream* s) {
    if (dynamic_cast<const Multimedia*>(s)) return "Multimedia";
    if (dynamic_cast<const Disposal*>(s))  return "Disposal";
    if (dynamic_cast<const Mask*>(s))      return "Mask";
    if (dynamic_cast<const Segmento*>(s))  return "Segmento";
    if (dynamic_cast<const Etapa*>(s))     return "Etapa";
    return "Stream";
}


// ═══════════════════════════════════════════════════════════════════════════
//  Cadena de previsualización fija (restricción del intérprete)
// ═══════════════════════════════════════════════════════════════════════════

const std::string& PreviewBridge::previewSuffix() {
    static const std::string kSuffix =
        "-c:v libx264 -preset ultrafast -tune zerolatency -crf 28 -r 20 "
        "-c:a aac -ar 22050 -ac 1 -b:a 64k -f mpegts - | "
        "ffplay -fflags nobuffer -flags low_delay -framedrop -sync ext -";
    return kSuffix;
}


// ═══════════════════════════════════════════════════════════════════════════
//  Constructor
// ═══════════════════════════════════════════════════════════════════════════

PreviewBridge::PreviewBridge(VideoProject& vp, SpecQueue& specs)
    : vp(vp), specs(specs) {}


// ═══════════════════════════════════════════════════════════════════════════
//  processStream()  — punto de entrada principal
// ═══════════════════════════════════════════════════════════════════════════

void PreviewBridge::processStream(Stream* stream) {
    if (!stream)
        throw std::runtime_error("PreviewBridge::processStream: stream nulo");

    const std::string payload  = buildPayload(stream);
    const std::string newChain = invokePreviewModule(payload);

    if (newChain.empty())
        throw std::runtime_error(
            "PreviewBridge: módulo Python devolvió chain vacía para Stream \""
            + stream->id + "\"");

    stream->chain = newChain;
}


// ═══════════════════════════════════════════════════════════════════════════
//  Paso 1 — serializePresets
// ═══════════════════════════════════════════════════════════════════════════

std::string PreviewBridge::serializePresets() const {
    json root;
    json specsArr = json::array();

    if (specs.empty()) {
        // Sin Specs declarados: un único preset con los valores DAVS por defecto
        json defaultSpec;
        defaultSpec["id"]       = "__default__";
        defaultSpec["type"]     = "AV";
        defaultSpec["mappings"] = json::array();

        json ovs;
        for (const auto& [k, v] : DAVS)
            ovs[k] = v;
        defaultSpec["OVS"] = ovs;

        specsArr.push_back(defaultSpec);
    } else {
        for (size_t i = 0; i < specs.size(); ++i) {
            const Spec& sp = specs[i];
            json jSpec;
            jSpec["id"]   = sp.id;
            jSpec["type"] = sp.type;

            json mappingsArr = json::array();
            for (const auto& m : sp.mappings)
                mappingsArr.push_back(m);
            jSpec["mappings"] = mappingsArr;

            json ovs;
            for (const auto& [k, v] : sp.OVS)
                ovs[k] = v;
            jSpec["OVS"] = ovs;

            specsArr.push_back(jSpec);
        }
    }

    root["specs"] = specsArr;
    return root.dump();
}


// ═══════════════════════════════════════════════════════════════════════════
//  Paso 1 — serializeStream
// ═══════════════════════════════════════════════════════════════════════════

std::string PreviewBridge::serializeStream(const Stream* s) const {
    json j;

    // ── Campos base (todos los Stream) ──────────────────────────────────────
    j["id"]       = s->id;
    j["type"]     = streamTypeName(s);
    j["i"]        = s->i;
    j["f"]        = s->f;
    j["entrance"] = s->entrance;
    j["walkout"]  = s->walkout;

    // apply como arreglo
    json applyArr = json::array();
    for (const auto& op : s->apply.sequence)
        applyArr.push_back(op);
    j["apply"] = applyArr;

    // precedencia directa (ids)
    json precArr = json::array();
    for (const auto& pid : s->getPrecedence())
        precArr.push_back(pid);
    j["precedence"] = precArr;

    // origin_paths: Multimedia del que depende este Stream (recursivo)
    std::vector<std::string> paths;
    std::unordered_set<std::string> visited;
    collectOriginPaths(s, paths, visited);

    json pathsArr = json::array();
    for (const auto& p : paths)
        pathsArr.push_back(p);
    j["origin_paths"] = pathsArr;

    // chain base (generada por ChainBuilder, con símbolos $KEY$ sin sustituir)
    j["chain_base"] = s->chain;

    // ── Campos exclusivos de Multimedia ─────────────────────────────────────
    if (const auto* mm = dynamic_cast<const Multimedia*>(s)) {
        j["filetype"] = mm->filetype;
        j["path"]     = mm->path;
        j["index"]    = mm->index;
    }

    // ── Campos exclusivos de Etapa ──────────────────────────────────────────
    if (const auto* etapa = dynamic_cast<const Etapa*>(s)) {
        j["subject_id"] = etapa->subject ? etapa->subject->id : "";
    }

    // ── Campos exclusivos de Segmento ───────────────────────────────────────
    if (const auto* seg = dynamic_cast<const Segmento*>(s)) {
        j["subject_id"] = seg->subject ? seg->subject->id : "";
        json contenidoArr = json::array();
        for (const auto& cid : seg->contenido)
            contenidoArr.push_back(cid);
        j["contenido"] = contenidoArr;
    }

    // ── Campos exclusivos de CompStream (Disposal / Mask) ───────────────────
    if (const auto* cs = dynamic_cast<const CompStream*>(s)) {
        json inputsArr = json::array();
        for (const auto& inp : cs->inputs)
            inputsArr.push_back(inp);
        j["inputs"]      = inputsArr;
        j["master_clip"] = cs->master_clip ? cs->master_clip->id : "";

        json keepArr = json::array();
        for (const auto& ka : cs->keep_audio)
            keepArr.push_back(ka);
        j["keep_audio"] = keepArr;
    }

    // masksrc exclusivo de Mask
    if (const auto* mask = dynamic_cast<const Mask*>(s)) {
        j["masksrc_id"] = mask->masksrc ? mask->masksrc->id : "";
    }

    return j.dump();
}


// ═══════════════════════════════════════════════════════════════════════════
//  Paso 2 — buildInputsChain
// ═══════════════════════════════════════════════════════════════════════════

std::string PreviewBridge::buildInputsChain(const Stream* stream) const {
    // Recolectar todos los Multimedia del árbol de precedencia del Stream
    std::vector<std::string> paths;
    std::unordered_set<std::string> visited;
    collectOriginPaths(stream, paths, visited);

    if (paths.empty()) return {};

    std::string chain;
    for (const auto& p : paths)
        chain += "-i \"" + p + "\" ";

    // Quitar espacio final
    if (!chain.empty() && chain.back() == ' ')
        chain.pop_back();

    return chain;
}

void PreviewBridge::collectOriginPaths(const Stream* s,
                                        std::vector<std::string>& paths,
                                        std::unordered_set<std::string>& visited) const
{
    if (!s || visited.count(s->id)) return;
    visited.insert(s->id);

    // Si el propio Stream es Multimedia, tomar su path
    if (const auto* mm = dynamic_cast<const Multimedia*>(s)) {
        // Insertar respetando el orden de index
        // Si el vector ya tiene suficiente tamaño, insertar en la posición correcta
        if (static_cast<int>(paths.size()) <= mm->index) {
            paths.resize(mm->index + 1);
        }
        if (paths[mm->index].empty())
            paths[mm->index] = mm->path;
        return;
    }

    // Si no es Multimedia, seguir la cadena de precedencia
    for (const auto& predId : s->getPrecedence()) {
        auto it = vp.elementos.find(predId);
        if (it != vp.elementos.end())
            collectOriginPaths(it->second, paths, visited);
    }

    // Para Mask: también incluir masksrc
    if (const auto* mask = dynamic_cast<const Mask*>(s)) {
        if (mask->masksrc)
            collectOriginPaths(mask->masksrc, paths, visited);
    }
}


// ═══════════════════════════════════════════════════════════════════════════
//  buildPrecedenceChain
// ═══════════════════════════════════════════════════════════════════════════

std::string PreviewBridge::buildPrecedenceChain(const Stream* stream) const {
    std::string chain;
    for (const auto& predId : stream->getPrecedence()) {
        chain += "[" + predId + "_proc_v]";
        chain += "[" + predId + "_proc_a]";
    }
    return chain;
}


// ═══════════════════════════════════════════════════════════════════════════
//  buildPayload
// ═══════════════════════════════════════════════════════════════════════════

std::string PreviewBridge::buildPayload(const Stream* stream) const {
    json payload;

    payload["global"]     = "ffmpeg";
    payload["inputs"]     = buildInputsChain(stream);
    payload["precedence"] = buildPrecedenceChain(stream);
    payload["preview"]    = previewSuffix();

    // apply como arreglo independiente (comodidad para el módulo Python)
    json applyArr = json::array();
    for (const auto& op : stream->apply.sequence)
        applyArr.push_back(op);
    payload["apply"] = applyArr;

    // Serializar Stream y PRESETS como sub-objetos JSON (no como strings anidados)
    payload["stream"]  = json::parse(serializeStream(stream));
    payload["presets"] = json::parse(serializePresets());

    return payload.dump(2); // pretty-print para facilitar la depuración Python
}


// ═══════════════════════════════════════════════════════════════════════════
//  invokePreviewModule
// ═══════════════════════════════════════════════════════════════════════════

std::string PreviewBridge::invokePreviewModule(const std::string& jsonPayload) const {
    // popen() (POSIX/glibc) sólo admite "r" o "w" — "r+" es inválido y
    // popen() devuelve NULL de inmediato (errno=EINVAL), sin llegar a
    // ejecutar nada. Por eso se escribe el payload a un archivo temporal
    // y se redirige por shell, usando un popen de solo lectura.
    const std::string tmpPath = "./.preview_payload.json";
    {
        std::ofstream tmp(tmpPath);
        if (!tmp) {
            throw std::runtime_error(
                "PreviewBridge: no se pudo crear archivo temporal de payload");
        }
        tmp << jsonPayload;
    }

    const std::string cmd =
        "python3 \"" + pythonScriptPath + "\" < \"" + tmpPath + "\"";

    FILE* pipe = popen(cmd.c_str(), "r");
    if (!pipe) {
        std::remove(tmpPath.c_str());
        throw std::runtime_error(
            "PreviewBridge: no se pudo abrir el módulo Python: \"" + cmd + "\"");
    }

    std::string result;
    {
        char buf[4096];
        while (fgets(buf, sizeof(buf), pipe))
            result += buf;
    }

    const int exitCode = pclose(pipe);
    std::remove(tmpPath.c_str());

    if (exitCode != 0) {
        throw std::runtime_error(
            "PreviewBridge: el módulo Python terminó con código " +
            std::to_string(exitCode) + " para Stream \"(ver JSON payload)\"");
    }

    while (!result.empty() && (result.back() == '\n' || result.back() == '\r'))
        result.pop_back();

    return result;
}