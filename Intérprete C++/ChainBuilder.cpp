#include "ChainBuilder.h"
#include "Settings.h"

#include <algorithm>
#include <fstream>
#include <stdexcept>

// ═══════════════════════════════════════════════════════════════════════════
//  Constructor
// ═══════════════════════════════════════════════════════════════════════════

ChainBuilder::ChainBuilder(VideoProject& vp, SpecQueue& specs)
    : vp(vp), specs(specs) {}


// ═══════════════════════════════════════════════════════════════════════════
//  build()  — orquestador principal
// ═══════════════════════════════════════════════════════════════════════════

void ChainBuilder::build(const StreamReadyCallback& onStreamReady) {
    countConsumers();               // Paso 1
    buildChains(onStreamReady);     // Paso 2  (+ envío a previsualización por Stream)
    appendSplits();                 // Paso 3
    assembleFilterGraph();          // Paso 4
    writeFiles();                   // Paso 5
    buildFinalCommands();           // Paso 6
}


// ═══════════════════════════════════════════════════════════════════════════
//  Paso 1 — countConsumers
// ═══════════════════════════════════════════════════════════════════════════

void ChainBuilder::countConsumers() {
    // Función auxiliar que añade `consumerId` a la lista de consumidores de `sourceId`
    auto registerConsumer = [&](const std::string& sourceId,
                                const std::string& consumerId) {
        auto& list = consumerList[sourceId];
        // Evitar duplicados (un Stream puede aparecer varias veces en inputs de un CompStream)
        if (std::find(list.begin(), list.end(), consumerId) == list.end())
            list.push_back(consumerId);
        consumerCount[sourceId] = static_cast<int>(list.size());
    };

    // Recorrer elementos de la Rutina
    for (const auto& id : vp.elementos_rutina) {
        Stream* s = vp.elementos.at(id);

        for (const auto& predId : s->getPrecedence())
            registerConsumer(predId, s->id);

        // Mask: también consume masksrc
        if (auto* mask = dynamic_cast<Mask*>(s))
            registerConsumer(mask->masksrc->id, mask->id);
    }
}


// ═══════════════════════════════════════════════════════════════════════════
//  Paso 2 — buildChains
// ═══════════════════════════════════════════════════════════════════════════

void ChainBuilder::buildChains(const StreamReadyCallback& onStreamReady) {
    // Primero los Multimedia (deben estar disponibles cuando los usen los Streams de Rutina)
    for (const auto& id : vp.recursos_multimedia) {
        Stream* s = vp.elementos.at(id);
        buildStreamChain(s);
        applyTransitions(s);          // entrance/walkout (xfade), si aplica
        if (onStreamReady) onStreamReady(s);
    }

    // Luego los Streams de la Rutina en orden de declaración
    for (const auto& id : vp.elementos_rutina) {
        Stream* s = vp.elementos.at(id);
        buildStreamChain(s);
        applyTransitions(s);          // entrance/walkout (xfade), si aplica
        if (onStreamReady) onStreamReady(s);
    }
}

void ChainBuilder::buildStreamChain(Stream* s) {
    if (auto* mm = dynamic_cast<Multimedia*>(s))
        buildMultimediaChain(mm);
    else if (auto* disp = dynamic_cast<Disposal*>(s))
        buildDisposalChain(disp);
    else if (auto* mask = dynamic_cast<Mask*>(s))
        buildMaskChain(mask);
    else
        buildSubjectChain(s);   // Etapa y Segmento
}


// ───────────────────────────────────────────────────────────────────────────
//  Cadena de Multimedia
// ───────────────────────────────────────────────────────────────────────────

void ChainBuilder::buildMultimediaChain(Multimedia* mm) {
    // Etiqueta de salida de la normalización
    const std::string outV = "[" + mm->id + "_v]";
    const std::string outA = "[" + mm->id + "_a]";

    // Cadena de normalización según filetype (los símbolos $KEY$ quedan literales)
    std::string normV, normA;

    if (mm->filetype == "video") {
        // Rango temporal con trim/atrim si se especifican i y/o f
        std::string trimV = "trim";
        std::string trimA = "atrim";
        if (!mm->i.empty()) { trimV += "=start=" + mm->i; trimA += "=start=" + mm->i; }
        if (!mm->f.empty()) {
            trimV += (mm->i.empty() ? "=end=" : ":end=") + mm->f;
            trimA += (mm->i.empty() ? "=end=" : ":end=") + mm->f;
        }
        // Si no hay rango, omitir trim
        const bool hasTrim = !mm->i.empty() || !mm->f.empty();

        normV = "[" + std::to_string(mm->index) + ":v]";
        normV += (hasTrim ? trimV + "," : "");
        normV += "setpts=PTS-STARTPTS"
                 ",fps=$FPS$"
                 ",scale=w=$WIDTH$:h=$HEIGHT$:force_original_aspect_ratio=decrease"
                 ",pad=$WIDTH$:$HEIGHT$:(ow-iw)/2:(oh-ih)/2"
                 ",colorspace=all=$COLORSPACE$"
                 + outV;

        normA = "[" + std::to_string(mm->index) + ":a]";
        normA += (hasTrim ? trimA + "," : "");
        normA += "asetpts=PTS-STARTPTS"
                 ",aresample=$SAMPLERATE$"
                 ",asetrate=$SAMPLERATE$"
                 ",loudnorm=I=$LUFS$:LRA=7:TP=-2"
                 + outA;
    }
    else if (mm->filetype == "imagen") {
        // La imagen se convierte en video de duración (f - i); requiere f obligatorio
        std::string dur = mm->f.empty() ? "5" : mm->f;   // fallback: 5 s si no se indicó f
        std::string start = mm->i.empty() ? "0" : mm->i;

        normV = "[" + std::to_string(mm->index) + ":v]"
                "loop=loop=-1:size=1:start=0"
                ",trim=start=" + start + ":end=" + dur +
                ",setpts=PTS-STARTPTS"
                ",fps=$FPS$"
                ",scale=w=$WIDTH$:h=$HEIGHT$:force_original_aspect_ratio=decrease"
                ",pad=$WIDTH$:$HEIGHT$:(ow-iw)/2:(oh-ih)/2"
                ",colorspace=all=$COLORSPACE$"
                + outV;

        // Imagen no tiene audio: generar silencio de la misma duración
        normA = "aevalsrc=0:c=stereo:s=$SAMPLERATE$:d=" + dur +
                "[" + mm->id + "_sil_a]"
                ";[" + mm->id + "_sil_a]"
                "loudnorm=I=$LUFS$:LRA=7:TP=-2"
                + outA;
    }
    else if (mm->filetype == "audio") {
        // El audio se convierte en video con imagen negra de su misma duración
        std::string trimA = "atrim";
        if (!mm->i.empty()) trimA += "=start=" + mm->i;
        if (!mm->f.empty()) trimA += (mm->i.empty() ? "=end=" : ":end=") + mm->f;
        const bool hasTrim = !mm->i.empty() || !mm->f.empty();

        const std::string dur = mm->f.empty() ? "" : mm->f;

        // Vídeo negro sintético de duración del audio
        normV = "color=c=black:s=$WIDTH$x$HEIGHT$:r=$FPS$"
                + (dur.empty() ? std::string("") : ":d=" + dur)
                + "[" + mm->id + "_blk_v]"
                ";[" + mm->id + "_blk_v]"
                "setpts=PTS-STARTPTS"
                + outV;

        normA = "[" + std::to_string(mm->index) + ":a]";
        normA += (hasTrim ? trimA + "," : "");
        normA += "asetpts=PTS-STARTPTS"
                 ",aresample=$SAMPLERATE$"
                 ",asetrate=$SAMPLERATE$"
                 ",loudnorm=I=$LUFS$:LRA=7:TP=-2"
                 + outA;
    }
    else {
        throw std::runtime_error(
            "Multimedia \"" + mm->id + "\": filetype desconocido \"" + mm->filetype + "\"");
    }

    // Aplicar operaciones del `apply` sobre las salidas de la normalización
    const std::string finalV = "[" + mm->id + "_proc_v]";
    const std::string finalA = "[" + mm->id + "_proc_a]";

    std::string applyPart;
    if (mm->apply.sequence.size() == 1 && mm->apply.sequence[0] == "null") {
        // Sin operaciones: renombrar directamente con la etiqueta final
        // (reemplazar la etiqueta de salida de norm por la final)
        // Usamos un truco: sustituir outV/outA por finalV/finalA en las cadenas norm
        auto replaceLabel = [](std::string chain,
                               const std::string& from,
                               const std::string& to) {
            auto pos = chain.rfind(from);
            if (pos != std::string::npos) chain.replace(pos, from.size(), to);
            return chain;
        };
        normV = replaceLabel(normV, outV, finalV);
        normA = replaceLabel(normA, outA, finalA);
        mm->chain = normV + ";" + normA;
    } else {
        applyPart = applyOps(outV, outA, mm->apply, finalV, finalA);
        mm->chain = normV + ";" + normA + ";" + applyPart;
    }
}


// ───────────────────────────────────────────────────────────────────────────
//  Cadena de Etapa y Segmento
// ───────────────────────────────────────────────────────────────────────────

void ChainBuilder::buildSubjectChain(Stream* s) {
    // Determinar de qué Stream toma precedencia
    std::string subjectId;
    if (auto* etapa = dynamic_cast<Etapa*>(s))
        subjectId = etapa->subject ? etapa->subject->id : "";
    else if (auto* seg = dynamic_cast<Segmento*>(s))
        subjectId = seg->subject ? seg->subject->id : "";

    if (subjectId.empty())
        throw std::runtime_error(
            "Stream \"" + s->id + "\": sin subject resuelto en montaje");

    // Etiqueta de entrada: si el subject tiene split, usar la asignada a este consumidor
    const std::string inV = resolveLabel(subjectId, s->id, "_v");
    const std::string inA = resolveLabel(subjectId, s->id, "_a");

    const std::string outV = "[" + s->id + "_proc_v]";
    const std::string outA = "[" + s->id + "_proc_a]";

    s->chain = applyOps(inV, inA, s->apply, outV, outA);
}


// ───────────────────────────────────────────────────────────────────────────
//  Cadena de Disposal
// ───────────────────────────────────────────────────────────────────────────

void ChainBuilder::buildDisposalChain(Disposal* disp) {
    // Inputs de video: etiquetas de los streams contenidos
    std::string videoInputs, audioInputs;
    for (const auto& inputId : disp->inputs) {
        videoInputs += resolveLabel(inputId, disp->id, "_v");
        audioInputs += resolveLabel(inputId, disp->id, "_a");
    }

    const std::string outV = "[" + disp->id + "_proc_v]";
    const std::string outA = "[" + disp->id + "_proc_a]";

    // La operación de Disposal (xstack/overlay) va sobre los inputs de video
    const std::string& op = disp->apply.sequence[0];

    // Cadena de video: todos los inputs de video → operación de disposición → outV
    std::string videoChain = videoInputs + op + outV;

    // Cadena de audio: mezclar pistas según keep_audio
    std::string audioChain;
    std::vector<std::string> audioSrcs;
    if (disp->keep_audio.empty()) {
        // Conservar todas
        for (const auto& inputId : disp->inputs)
            audioSrcs.push_back(resolveLabel(inputId, disp->id, "_a"));
    } else {
        for (const auto& kaId : disp->keep_audio)
            audioSrcs.push_back(resolveLabel(kaId, disp->id, "_a"));
    }

    if (audioSrcs.empty()) {
        // Sin audio: generar silencio
        audioChain = "aevalsrc=0:c=stereo:s=$SAMPLERATE$" + outA;
    } else if (audioSrcs.size() == 1) {
        // Una sola pista: pasar directamente
        audioChain = audioSrcs[0] + "anull" + outA;
    } else {
        // CORRECCIÓN: la ternaria original `(disp->master_clip ? "first" :
        // "first")` siempre devolvía "first" sin importar si había
        // master_clip — el puntero se resolvía pero nunca se usaba.
        // Regla de negocio: el Disposal toma la duración de `master_clip`
        // si está definido; si no, la del primer Stream contenido.
        // `amix` sólo admite duration=longest|shortest|first, por lo que
        // honramos la regla colocando primero, en `audioSrcs`, la pista
        // correspondiente a `master_clip` (si existe) antes de mezclar
        // con duration=first.
        if (disp->master_clip) {
            const std::string masterLabel =
                resolveLabel(disp->master_clip->id, disp->id, "_a");
            auto it = std::find(audioSrcs.begin(), audioSrcs.end(), masterLabel);
            if (it != audioSrcs.end() && it != audioSrcs.begin())
                std::iter_swap(audioSrcs.begin(), it);
        }

        // Mezclar con amix
        for (const auto& src : audioSrcs)
            audioChain += src;
        audioChain += "amix=inputs=" + std::to_string(audioSrcs.size())
                    + ":duration=first" + outA;
    }

    disp->chain = videoChain + ";" + audioChain;
}


// ───────────────────────────────────────────────────────────────────────────
//  Cadena de Mask
// ───────────────────────────────────────────────────────────────────────────

void ChainBuilder::buildMaskChain(Mask* mask) {
    // maskedmerge requiere: [base][overlay][mascara] maskedmerge [out]
    // La documentación de FFmpeg para maskedmerge:
    //   filtro 0 = stream base, filtro 1 = stream a superponer, filtro 2 = máscara

    if (mask->inputs.size() < 2)
        throw std::runtime_error(
            "Mask \"" + mask->id + "\": se requieren mínimo 2 inputs");

    const std::string baseId    = mask->inputs[0];
    const std::string overlayId = mask->inputs[1];
    const std::string masksrcId = mask->masksrc->id;

    const std::string inBase    = resolveLabel(baseId,    mask->id, "_v");
    const std::string inOverlay = resolveLabel(overlayId, mask->id, "_v");
    const std::string inMask    = resolveLabel(masksrcId, mask->id, "_v");

    const std::string outV = "[" + mask->id + "_proc_v]";
    const std::string outA = "[" + mask->id + "_proc_a]";

    const std::string& op = mask->apply.sequence[0];  // "maskedmerge"

    std::string videoChain = inBase + inOverlay + inMask + op + outV;

    // Audio: igual que Disposal
    std::string audioChain;
    std::vector<std::string> audioSrcs;
    if (mask->keep_audio.empty()) {
        for (const auto& inputId : mask->inputs)
            audioSrcs.push_back(resolveLabel(inputId, mask->id, "_a"));
    } else {
        for (const auto& kaId : mask->keep_audio)
            audioSrcs.push_back(resolveLabel(kaId, mask->id, "_a"));
    }

    if (audioSrcs.empty()) {
        audioChain = "aevalsrc=0:c=stereo:s=$SAMPLERATE$" + outA;
    } else if (audioSrcs.size() == 1) {
        audioChain = audioSrcs[0] + "anull" + outA;
    } else {
        // CORRECCIÓN: igual que en buildDisposalChain, `master_clip` debe
        // determinar la duración de la mezcla; se honra colocándolo
        // primero en `audioSrcs` antes de mezclar con duration=first.
        if (mask->master_clip) {
            const std::string masterLabel =
                resolveLabel(mask->master_clip->id, mask->id, "_a");
            auto it = std::find(audioSrcs.begin(), audioSrcs.end(), masterLabel);
            if (it != audioSrcs.end() && it != audioSrcs.begin())
                std::iter_swap(audioSrcs.begin(), it);
        }
        for (const auto& src : audioSrcs)
            audioChain += src;
        audioChain += "amix=inputs=" + std::to_string(audioSrcs.size()) + ":duration=first" + outA;
    }

    mask->chain = videoChain + ";" + audioChain;
}


// ═══════════════════════════════════════════════════════════════════════════
//  applyTransitions — entrance/walkout (xfade)
// ═══════════════════════════════════════════════════════════════════════════
//
// Ver documentación completa de la regla en ChainBuilder.h.
// Formato esperado: "<transition>[:<duration>]" (duration en segundos,
// default 1.0). Si `s->entrance`/`s->walkout` están vacíos, no hace nada.

namespace {
    void parseTransitionSpec(const std::string& spec,
                              std::string& name, std::string& duration) {
        auto pos = spec.find(':');
        if (pos == std::string::npos) {
            name = spec;
            duration = "1.0";
        } else {
            name = spec.substr(0, pos);
            duration = spec.substr(pos + 1);
            if (duration.empty()) duration = "1.0";
        }
    }

    // Sustituye, dentro de `chain`, la ÚLTIMA aparición de `from` por `to`
    // (la última aparición es la etiqueta de salida real de la cadena).
    std::string replaceLastLabel(std::string chain,
                                  const std::string& from,
                                  const std::string& to) {
        auto pos = chain.rfind(from);
        if (pos != std::string::npos) chain.replace(pos, from.size(), to);
        return chain;
    }
}

void ChainBuilder::applyTransitions(Stream* s) {
    if (s->entrance.empty() && s->walkout.empty()) return;

    const std::string outV = "[" + s->id + "_proc_v]";
    const std::string outA = "[" + s->id + "_proc_a]";

    // Etapa intermedia: redirige la salida actual de `s->chain` a una
    // etiqueta temporal, para luego producir la etiqueta final "_proc_*"
    // como salida de las transiciones (así ningún consumidor —resuelto vía
    // resolveLabel()— necesita saber que hubo entrance/walkout).
    std::string curV = "[" + s->id + "_tx0_v]";
    std::string curA = "[" + s->id + "_tx0_a]";
    s->chain = replaceLastLabel(s->chain, outV, curV);
    s->chain = replaceLastLabel(s->chain, outA, curA);

    std::string extra; // fragmentos adicionales a anexar a s->chain

    if (!s->entrance.empty()) {
        std::string name, dur;
        parseTransitionSpec(s->entrance, name, dur);

        const std::string blkV = "[" + s->id + "_entblk_v]";
        const std::string silA = "[" + s->id + "_entsil_a]";
        const std::string nextV = "[" + s->id + "_tx1_v]";
        const std::string nextA = "[" + s->id + "_tx1_a]";

        // Fuente sintética negra/silenciosa de la duración de la transición
        extra += ";color=c=black:s=$WIDTH$x$HEIGHT$:r=$FPS$:d=" + dur + blkV;
        extra += ";aevalsrc=0:c=stereo:s=$SAMPLERATE$:d=" + dur + silA;

        // xfade (video) / acrossfade (audio) contra la fuente sintética:
        // produce el efecto de entrada con offset=0 (inicio de la secuencia)
        extra += ";" + blkV + curV
               + "xfade=transition=" + name + ":duration=" + dur + ":offset=0"
               + nextV;
        extra += ";" + silA + curA
               + "acrossfade=d=" + dur + nextA;

        curV = nextV;
        curA = nextA;
    }

    if (!s->walkout.empty()) {
        std::string name, dur;
        parseTransitionSpec(s->walkout, name, dur);

        const std::string revV   = "[" + s->id + "_wkrev_v]";
        const std::string revA   = "[" + s->id + "_wkrev_a]";
        const std::string blkV   = "[" + s->id + "_wkblk_v]";
        const std::string silA   = "[" + s->id + "_wksil_a]";
        const std::string xfV    = "[" + s->id + "_wkxf_v]";
        const std::string xfA    = "[" + s->id + "_wkxf_a]";

        extra += ";color=c=black:s=$WIDTH$x$HEIGHT$:r=$FPS$:d=" + dur + blkV;
        extra += ";aevalsrc=0:c=stereo:s=$SAMPLERATE$:d=" + dur + silA;

        // Truco reverse/xfade(offset=0)/reverse: logra el fundido de SALIDA
        // sin necesitar conocer la duración total de la secuencia (el
        // fundido de entrada siempre puede anclarse a offset=0; invertimos,
        // aplicamos el mismo xfade en offset=0 y volvemos a invertir).
        extra += ";" + curV + "reverse" + revV;
        extra += ";" + curA + "areverse" + revA;
        extra += ";" + blkV + revV
               + "xfade=transition=" + name + ":duration=" + dur + ":offset=0"
               + xfV;
        extra += ";" + silA + revA
               + "acrossfade=d=" + dur + xfA;
        extra += ";" + xfV + "reverse" + outV;
        extra += ";" + xfA + "areverse" + outA;
    } else {
        // Sin walkout: la última etiqueta intermedia ES la final "_proc_*"
        extra += ";" + curV + "null" + outV;
        extra += ";" + curA + "anull" + outA;
    }

    s->chain += extra;
}


// ═══════════════════════════════════════════════════════════════════════════
//  Paso 3 — appendSplits
// ═══════════════════════════════════════════════════════════════════════════

void ChainBuilder::appendSplits() {
    auto appendSplitToStream = [&](Stream* s) {
        const std::string baseId = s->id;

        // Sufijos a considerar
        for (const std::string& suffix : {"_v", "_a"}) {
            const std::string srcLabel = "[" + baseId + "_proc" + suffix + "]";
            auto it = consumerList.find(baseId);
            if (it == consumerList.end()) continue;

            const auto& consumers = it->second;
            const int n = static_cast<int>(consumers.size());
            if (n <= 1) continue;

            // Generar etiquetas de salida del split
            std::vector<std::string> outLabels;
            for (const auto& cId : consumers)
                outLabels.push_back("[" + baseId + "_" + cId + suffix + "]");

            // Elegir filtro split correcto según sufijo
            const std::string splitFilter = (suffix == "_a") ? "asplit" : "split";

            std::string splitChain = srcLabel
                + splitFilter + "=" + std::to_string(n);
            for (const auto& lbl : outLabels)
                splitChain += lbl;

            s->chain += ";" + splitChain;
        }
    };

    for (const auto& id : vp.recursos_multimedia)
        appendSplitToStream(vp.elementos.at(id));
    for (const auto& id : vp.elementos_rutina)
        appendSplitToStream(vp.elementos.at(id));
}


// ═══════════════════════════════════════════════════════════════════════════
//  Paso 4 — assembleFilterGraph
// ═══════════════════════════════════════════════════════════════════════════

void ChainBuilder::assembleFilterGraph() {
    std::string fg;

    auto appendChain = [&](const std::string& chain) {
        if (chain.empty()) return;
        if (!fg.empty()) fg += ";";
        fg += chain;
    };

    for (const auto& id : vp.recursos_multimedia)
        appendChain(vp.elementos.at(id)->chain);
    for (const auto& id : vp.elementos_rutina)
        appendChain(vp.elementos.at(id)->chain);

    filterGraph = std::move(fg);
}


// ═══════════════════════════════════════════════════════════════════════════
//  Paso 5 — writeFiles
// ═══════════════════════════════════════════════════════════════════════════

void ChainBuilder::writeFiles() {
    // Archivo base (con símbolos sin sustituir)
    {
        std::ofstream f("./composicion.txt");
        if (!f.is_open())
            throw std::runtime_error("No se pudo escribir ./composicion.txt");
        f << filterGraph;
    }

    if (specs.empty()) return;

    // Una copia por Spec con símbolos sustituidos
    for (size_t i = 0; i < specs.size(); ++i) {
        const Spec& spec = specs[i];
        const std::string path = "./composicion_" + spec.id + ".txt";
        std::ofstream f(path);
        if (!f.is_open())
            throw std::runtime_error("No se pudo escribir " + path);
        f << substituteSymbols(filterGraph, spec.OVS);
    }
}


// ═══════════════════════════════════════════════════════════════════════════
//  Paso 6 — buildFinalCommands
// ═══════════════════════════════════════════════════════════════════════════

void ChainBuilder::buildFinalCommands() {
    // Cadena de inputs (orden = index del Multimedia)
    // Primero ordenamos los Multimedia por index
    std::vector<Multimedia*> multis;
    for (const auto& id : vp.recursos_multimedia) {
        auto* mm = dynamic_cast<Multimedia*>(vp.elementos.at(id));
        if (mm) multis.push_back(mm);
    }
    std::sort(multis.begin(), multis.end(),
              [](const Multimedia* a, const Multimedia* b) { return a->index < b->index; });

    std::string inputsChain;
    for (const auto* mm : multis) {
        // CORRECCIÓN: input_opts (argumentos previos al -i de cada
        // Multimedia) se capturaba pero nunca se usaba al construir el
        // comando final.
        if (!mm->input_opts.empty())
            inputsChain += mm->input_opts + " ";
        inputsChain += "-i \"" + mm->path + "\" ";
    }

    // CORRECCIÓN: la sección `Global` de `Metadatos` (argumentos [global]
    // de FFMPEG) no se aplicaba en ningún punto del comando final.
    const std::string globalArgs = vp.metadatosGlobal.empty()
        ? "" : (vp.metadatosGlobal + " ");

    // CORRECCIÓN: el resto de claves de `Metadatos` ("Titulo", "Autor",
    // etc.) deben escribirse como `-metadata clave=valor` dentro del
    // contenedor de cada salida ("Al final del montaje, se escriben los
    // metadatos dentro del contenedor de c/salida").
    std::string metadataFlags;
    for (const auto& [k, v] : vp.metadatosFields)
        metadataFlags += "-metadata " + k + "=\"" + v + "\" ";

    // Determinar el último Stream de la Rutina (para mapping por defecto)
    const std::string lastId = vp.elementos_rutina.empty()
        ? "" : vp.elementos_rutina.back();

    auto buildCmd = [&](const Spec* spec,
                        const std::unordered_map<std::string, std::string>& ovs,
                        const std::string& composicionPath,
                        int specIdx) -> std::string
    {
        std::string cmd = "ffmpeg " + globalArgs + inputsChain;
        cmd += "-filter_complex_script \"" + composicionPath + "\" ";

        // Mappings
        std::vector<std::string> mappings;
        if (spec && !spec->mappings.empty()) {
            for (const auto& mid : spec->mappings) {
                mappings.push_back("-map \"[" + mid + "_proc_v]\"");
                mappings.push_back("-map \"[" + mid + "_proc_a]\"");
            }
        } else if (!lastId.empty()) {
            // Usar el último Stream de la Rutina
            mappings.push_back("-map \"[" + lastId + "_proc_v]\"");
            mappings.push_back("-map \"[" + lastId + "_proc_a]\"");
        }

        for (const auto& m : mappings)
            cmd += m + " ";

        // Opciones de output según Spec
        const std::string vcodec    = ovs.count("VCODEC")    ? ovs.at("VCODEC")    : "libx264";
        const std::string acodec    = ovs.count("ACODEC")    ? ovs.at("ACODEC")    : "aac";
        const std::string fps       = ovs.count("FPS")       ? ovs.at("FPS")       : "30";
        const std::string nchannels = ovs.count("NCHANNELS") ? ovs.at("NCHANNELS") : "2";
        const std::string bitrate   = ovs.count("BITRATE")   ? ovs.at("BITRATE")   : "400k";
        const std::string container = ovs.count("CONTAINER") ? ovs.at("CONTAINER") : "mkv";

        cmd += "-r " + fps + " ";
        cmd += "-ac " + nchannels + " ";
        cmd += "-c:v " + vcodec + " ";
        cmd += "-c:a " + acodec + " ";
        cmd += "-b:a " + bitrate + " ";
        cmd += metadataFlags;   // -metadata clave=valor ... (CORRECCIÓN 3)

        const std::string outName = spec
            ? ("./salida_" + spec->id + "." + container)
            : ("./salida." + container);
        cmd += "\"" + outName + "\"";

        return cmd;
    };

    if (specs.empty()) {
        // Comando único con defaults DAVS
        finalCommands.push_back(buildCmd(nullptr, DAVS, "./composicion.txt", 0));
    } else {
        for (size_t i = 0; i < specs.size(); ++i) {
            const Spec& spec = specs[i];
            const std::string composPath = "./composicion_" + spec.id + ".txt";
            finalCommands.push_back(buildCmd(&spec, spec.OVS, composPath, static_cast<int>(i)));
        }
    }
}


// ═══════════════════════════════════════════════════════════════════════════
//  Helpers
// ═══════════════════════════════════════════════════════════════════════════

std::string ChainBuilder::applyOps(const std::string& inV,
                                   const std::string& inA,
                                   const Operations&  ops,
                                   const std::string& outV,
                                   const std::string& outA) const
{
    // Cadenas de video y audio se construyen en paralelo
    // Cada operación se aplica al stream de video y al de audio si aplica.
    // Por ahora generamos una cadena simple: todas las ops en serie sobre V,
    // y "anull" en A si la op no es de audio.
    // El módulo de previsualización (Python) enriquecerá con parámetros reales.

    const auto& seq = ops.sequence;

    if (seq.size() == 1 && seq[0] == "null") {
        // Filtros nulos: simplemente pasar el stream
        return inV + "null" + outV + ";" + inA + "anull" + outA;
    }

    // Concatenar ops en cadena de video; audio pasa con anull
    std::string videoChain = inV;
    for (size_t i = 0; i < seq.size(); ++i) {
        if (i > 0) videoChain += ",";
        videoChain += seq[i];
    }
    videoChain += outV;

    std::string audioChain = inA + "anull" + outA;

    return videoChain + ";" + audioChain;
}

std::string ChainBuilder::resolveLabel(const std::string& sourceId,
                                       const std::string& consumerId,
                                       const std::string& suffix) const
{
    auto it = consumerList.find(sourceId);
    if (it == consumerList.end() || it->second.size() <= 1) {
        // Un solo consumidor: usar etiqueta base de salida
        return "[" + sourceId + "_proc" + suffix + "]";
    }
    // Varios consumidores: etiqueta de split específica para este consumidor
    return "[" + sourceId + "_" + consumerId + suffix + "]";
}

std::string ChainBuilder::splitSuffix(const std::string& baseLabel,
                                      const std::vector<std::string>& outLabels) const
{
    std::string s = baseLabel + "split=" + std::to_string(outLabels.size());
    for (const auto& lbl : outLabels)
        s += lbl;
    return s;
}

std::string ChainBuilder::substituteSymbols(
    const std::string& src,
    const std::unordered_map<std::string, std::string>& ovs)
{
    std::string result = src;
    for (const auto& [key, val] : ovs) {
        const std::string token = "$" + key + "$";
        std::string::size_type pos = 0;
        while ((pos = result.find(token, pos)) != std::string::npos) {
            result.replace(pos, token.size(), val);
            pos += val.size();
        }
    }
    return result;
}
