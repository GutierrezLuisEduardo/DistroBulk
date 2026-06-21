#ifndef PREVIEWBRIDGE_H
#define PREVIEWBRIDGE_H

#include <string>
#include <vector>
#include "Stream.h"
#include "Spec.h"

/*
 * PreviewBridge — Módulo Intermediario Montaje-Previsualización
 * =============================================================
 *
 * Responsabilidades (según arquitectura del intérprete):
 *   1. Recibir un Stream y los PRESETS (conjunto de Specs + DAVS por defecto)
 *      del módulo de montaje, tras haber construido su `chain`.
 *   2. Serializar el Stream y los PRESETS a JSON.
 *   3. Calcular la cadena de inputs FFMPEG a partir de los origin_paths
 *      del Stream: "-i {path_1} ... -i {path_n}"
 *   4. Entregar al módulo de previsualización (Python/PyQt5):
 *        - JSON PRESETS
 *        - JSON Stream
 *        - Cadena global ("ffmpeg")
 *        - Cadena ffmpeg_inputs
 *        - Cadena de precedencia (Stream.getPrecedence())
 *        - Arreglo de apply (nombres de operaciones)
 *        - Cadena de previsualización (opciones ffplay ultrafast)
 *   5. Recibir de vuelta la `chain` producida por el módulo de previsualización
 *      (con los parámetros reales, pero SIN símbolos sustituidos) y escribirla
 *      en stream->chain.
 *
 * Cadena de previsualización fija (restricción del intérprete):
 *   "-c:v libx264 -preset ultrafast -tune zerolatency -crf 28 -r 20
 *    -c:a aac -ar 22050 -ac 1 -b:a 64k -f mpegts - | ffplay
 *    -fflags nobuffer -flags low_delay -framedrop -sync ext -"
 *
 * Uso:
 *   PreviewBridge bridge(vp, specs);
 *   bridge.processStream(stream);
 *   // stream->chain queda escrita con los parámetros capturados por el módulo Python.
 */
class PreviewBridge {
public:
    PreviewBridge(VideoProject& vp, SpecQueue& specs);

    /*
     * processStream()
     * ---------------
     * Punto de entrada principal.
     * Recibe un Stream (cuya `chain` base ya fue escrita por ChainBuilder),
     * lo serializa junto con los PRESETS, invoca el módulo de previsualización
     * y escribe la `chain` final resultante en stream->chain.
     *
     * Lanza std::runtime_error si la comunicación con el módulo Python falla.
     */
    void processStream(Stream* stream);

    /*
     * Cadena de previsualización fija (solo lectura).
     * Usada por el módulo Python para componer el comando ffplay.
     */
    static const std::string& previewSuffix();

private:
    VideoProject& vp;
    SpecQueue&    specs;

    // ═══════════════════════════════════════════════════════════════════════
    //  Serialización
    // ═══════════════════════════════════════════════════════════════════════

    /*
     * serializePresets()
     * ------------------
     * Construye un objeto JSON con todos los Specs de la SpecQueue.
     * Si la cola está vacía, incluye un único preset con los valores DAVS.
     *
     * Esquema resultante:
     * {
     *   "specs": [
     *     {
     *       "id":       "...",
     *       "type":     "Video|Audio|AV",
     *       "mappings": ["id1", "id2"],
     *       "OVS": { "WIDTH": "1920", "HEIGHT": "1080", ... }
     *     },
     *     ...
     *   ]
     * }
     */
    std::string serializePresets() const;

    /*
     * serializeStream()
     * -----------------
     * Construye un objeto JSON con los campos del Stream relevantes para
     * la previsualización:
     *
     * {
     *   "id":           "...",
     *   "type":         "Multimedia|Etapa|Segmento|Disposal|Mask",
     *   "i":            "...",     // cadena vacía si no especificado
     *   "f":            "...",
     *   "entrance":     "...",
     *   "walkout":      "...",
     *   "apply":        ["op1", "op2"],
     *   "precedence":   ["id_prec_1", "id_prec_2"],
     *   "origin_paths": ["/ruta/a.mp4", "/ruta/b.mp3"]
     * }
     *
     * Para Multimedia también incluye "filetype", "path" e "index".
     */
    std::string serializeStream(const Stream* stream) const;

    // ═══════════════════════════════════════════════════════════════════════
    //  Cadenas de comando
    // ═══════════════════════════════════════════════════════════════════════

    /*
     * buildInputsChain()
     * ------------------
     * Calcula la cadena de inputs FFMPEG a partir de los origin_paths del Stream.
     * Recorre los paths en orden de precedencia, resuelve el índice de cada
     * Multimedia correspondiente y devuelve:
     *   "-i \"path_0\" -i \"path_1\" ... -i \"path_n\""
     *
     * Los paths se deducen de vp.elementos (los ids de getPrecedence()
     * se siguen hasta llegar a Multimedia).
     */
    std::string buildInputsChain(const Stream* stream) const;

    /*
     * collectOriginPaths()
     * --------------------
     * Recorre el árbol de precedencia del Stream de forma recursiva hasta
     * alcanzar nodos Multimedia y acumula sus paths en orden de aparición.
     * Respeta el orden de `index` para mantener coherencia con los inputs.
     */
    void collectOriginPaths(const Stream* stream,
                            std::vector<std::string>& paths,
                            std::unordered_set<std::string>& visited) const;

    /*
     * buildPrecedenceChain()
     * ----------------------
     * Devuelve la cadena de etiquetas de precedencia directa del Stream,
     * en formato de etiquetas FFMPEG listas para concatenar al filter_complex:
     *   "[id_prec_1_proc_v][id_prec_1_proc_a]..."
     *
     * Es la cadena de entrada al filtro del Stream dentro del filter_graph.
     */
    std::string buildPrecedenceChain(const Stream* stream) const;

    // ═══════════════════════════════════════════════════════════════════════
    //  Comunicación con el módulo Python
    // ═══════════════════════════════════════════════════════════════════════

    /*
     * invokePreviewModule()
     * ---------------------
     * Serializa todos los datos requeridos en un objeto JSON y los pasa al
     * módulo Python de previsualización mediante stdin/stdout (popen).
     *
     * El JSON de entrada al proceso Python tiene la forma:
     * {
     *   "global":      "ffmpeg",
     *   "inputs":      "-i \"...\" -i \"...\"",
     *   "precedence":  "[id_v][id_a]...",
     *   "apply":       ["op1", "op2"],
     *   "preview":     "-c:v libx264 ... | ffplay ...",
     *   "stream":      { <serializeStream()> },
     *   "presets":     { <serializePresets()> }
     * }
     *
     * El módulo Python devuelve por stdout únicamente la `chain` resultante
     * (cadena de texto sin símbolos sustituidos).
     *
     * Lanza std::runtime_error si el proceso Python no puede abrirse o
     * devuelve una cadena vacía.
     */
    std::string invokePreviewModule(const std::string& jsonPayload) const;

    /*
     * buildPayload()
     * --------------
     * Arma el JSON completo listo para invokePreviewModule().
     */
    std::string buildPayload(const Stream* stream) const;

    // ── Configuración del módulo Python ─────────────────────────────────────
    // Ruta al script de previsualización (puede configurarse en tiempo de
    // construcción o inyectarse desde main.cpp).
    std::string pythonScriptPath = "preview_module.py";
};

#endif // PREVIEWBRIDGE_H
