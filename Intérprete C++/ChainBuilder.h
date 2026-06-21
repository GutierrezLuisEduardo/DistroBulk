#ifndef CHAINBUILDER_H
#define CHAINBUILDER_H

#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <functional>
#include "VideoProject.h"
#include "Spec.h"
#include "Stream.h"

/*
 * ChainBuilder — Módulo de Montaje de Cadenas
 * ============================================
 *
 * Responsabilidades (según arquitectura del intérprete):
 *   1. Recorrer todos los Streams en orden de declaración del RCY.
 *   2. Para cada Stream, construir su `chain` FFMPEG:
 *        - Multimedia  → cadena de normalización según `filetype` + apply.
 *        - Etapa/Segmento → cadena con precedencia de su `subject`.
 *        - Disposal/Mask  → cadena multi-input con operación de composición.
 *   3. Calcular los `split` necesarios: todo Stream con N > 1 consumidores
 *      genera un split de N salidas.
 *   4. Concatenar todas las cadenas con `;` para formar el `filter_graph`.
 *   5. Armar la cadena de `-i` de inputs y los bloques de mapping/output
 *      para cada Spec (o uno por defecto si no hay Specs).
 *   6. Escribir:
 *        - `./composicion.txt`         — filter_graph base (con símbolos $KEY$).
 *        - `./composicion_{spec_id}.txt` — una versión por Spec con símbolos sustituidos.
 *
 * Uso:
 *   ChainBuilder cb(vp, specs);
 *   cb.build([&](Stream* s){ bridge.processStream(s); });
 *   // Los archivos ./composicion*.txt quedan escritos al disco
 *   // YA con los parámetros reales capturados en la previsualización.
 *   // Acceso opcional al filter_graph base:
 *   const std::string& fg = cb.getFilterGraph();
 */
class ChainBuilder {
public:
    ChainBuilder(VideoProject& vp, SpecQueue& specs);

    /*
     * Tipo de callback invocado, para CADA Stream, inmediatamente después
     * de construir su `chain` "cruda" (buildStreamChain) y ANTES de
     * ensamblar el filter_graph (assembleFilterGraph) / escribir los
     * archivos .txt / construir finalCommands.
     *
     * CORRECCIÓN (orden de ejecución, ver Documentación → "Módulo de
     * montaje de cadenas", pasos 3→4→5→6): la doc especifica que el envío
     * al módulo intermediario (PreviewBridge) ocurre DENTRO de la
     * iteración de Streams, antes de los pasos 4 (assembleFilterGraph),
     * 5 (writeFiles) y 6 (buildFinalCommands). Antes, main.cpp llamaba
     * build() completo (que ya ejecutaba esos 3 pasos con la chain cruda)
     * y SÓLO DESPUÉS invocaba PreviewBridge::processStream() por cada
     * Stream; los archivos .txt y finalCommands quedaban entonces escritos
     * con la cadena sin los parámetros reales elegidos en la GUI.
     *
     * Pasando este callback a build(), cada `stream->chain` queda
     * actualizado con la chain "real" (vía PreviewBridge) ANTES de que
     * se concatenen, escriban y compilen los comandos finales.
     */
    using StreamReadyCallback = std::function<void(Stream*)>;

    /*
     * build()
     * -------
     * Punto de entrada principal.  Orquesta todos los pasos del módulo.
     * Si se provee `onStreamReady`, se invoca para cada Stream justo
     * después de construir su chain base y antes de ensamblar el
     * filter_graph (ver StreamReadyCallback). Es responsabilidad del
     * llamador (main.cpp) pasar aquí la previsualización (PreviewBridge).
     * Lanza std::runtime_error ante cualquier incoherencia estructural.
     */
    void build(const StreamReadyCallback& onStreamReady = nullptr);

    /* Devuelve el filter_graph base (con símbolos $KEY$ sin sustituir). */
    const std::string& getFilterGraph() const { return filterGraph; }

    /* Devuelve los comandos FFMPEG finales, uno por Spec (o uno por defecto). */
    const std::vector<std::string>& getCommands() const { return finalCommands; }

private:
    VideoProject& vp;
    SpecQueue&    specs;

    // filter_graph resultante (símbolos sin sustituir)
    std::string filterGraph;

    // Comandos FFMPEG finales (uno por Spec)
    std::vector<std::string> finalCommands;

    // ── Conteo de consumidores por id de Stream ─────────────────────────────
    // k: id de Stream  →  v: número de Streams que lo usan como precedencia
    std::unordered_map<std::string, int> consumerCount;

    // ── Etiquetas de salida ya emitidas (para detectar colisiones) ──────────
    std::unordered_set<std::string> usedLabels;

    // ═══════════════════════════════════════════════════════════════════════
    //  Pasos del módulo
    // ═══════════════════════════════════════════════════════════════════════

    /*
     * Paso 1 — countConsumers()
     * ─────────────────────────
     * Recorre todos los Streams y cuenta cuántos consumen cada id.
     * El resultado queda en `consumerCount`.
     */
    void countConsumers();

    /*
     * Paso 2 — buildChains()
     * ──────────────────────
     * Itera sobre recursos_multimedia y luego sobre elementos_rutina
     * (en ese orden, que es el orden de declaración en el RCY), llama
     * buildStreamChain() para cada Stream y, si se proveyó, invoca
     * `onStreamReady` inmediatamente después para ese mismo Stream
     * (ver StreamReadyCallback más arriba).
     */
    void buildChains(const StreamReadyCallback& onStreamReady);

    /*
     * buildStreamChain()
     * ──────────────────
     * Delega en el método especializado según el tipo de Stream.
     * Escribe el resultado en stream->chain.
     */
    void buildStreamChain(Stream* s);

    /* Cadena de normalización + apply para un Multimedia. */
    void buildMultimediaChain(Multimedia* mm);

    /* Cadena de operaciones sobre la precedencia (subject) de Etapa/Segmento. */
    void buildSubjectChain(Stream* s);   // aplica a Etapa y Segmento

    /* Cadena multi-input para Disposal. */
    void buildDisposalChain(Disposal* disp);

    /* Cadena multi-input para Mask. */
    void buildMaskChain(Mask* mask);

    /*
     * Paso 3 — appendSplits()
     * ───────────────────────
     * Para cada Stream con N > 1 consumidores, añade una cadena split
     * de N salidas al final de stream->chain.
     */
    void appendSplits();

    /*
     * Paso 4 — assembleFilterGraph()
     * ──────────────────────────────
     * Concatena todas las chain con `;` siguiendo el orden:
     *   1. recursos_multimedia (Multimedia)
     *   2. elementos_rutina (Streams de la Rutina)
     * Escribe el resultado en `filterGraph`.
     */
    void assembleFilterGraph();

    /*
     * Paso 5 — writeFiles()
     * ─────────────────────
     * Escribe `./composicion.txt` (base) y una copia por Spec con los
     * símbolos $KEY$ sustituidos por los valores de OVS del Spec.
     * Si no hay Specs, escribe sólo `./composicion.txt`.
     */
    void writeFiles();

    /*
     * Paso 6 — buildFinalCommands()
     * ─────────────────────────────
     * Para cada Spec (o uno por defecto), construye el comando FFMPEG
     * completo: [global de Metadatos] + inputs (con `input_opts` por
     * Multimedia) + -filter_complex_script + mapping + output + flags
     * `-metadata` (CORRECCIÓN: antes Metadatos no se implementaba en
     * ningún punto del montaje).
     * Guarda los comandos en `finalCommands`.
     */
    void buildFinalCommands();

    // ═══════════════════════════════════════════════════════════════════════
    //  Helpers
    // ═══════════════════════════════════════════════════════════════════════

    /*
     * applyOps()
     * ──────────
     * Dado el label de entrada de video (inV) y el de audio (inA),
     * y la secuencia de operaciones del Stream, devuelve el fragmento
     * de cadena FFMPEG que aplica todas las operaciones, dejando como
     * salidas los labels outV y outA.
     *
     * Si apply = {"null"}, se emite un simple rename con `null`.
     */
    std::string applyOps(const std::string& inV,
                         const std::string& inA,
                         const Operations&  ops,
                         const std::string& outV,
                         const std::string& outA) const;

    /*
     * normChainMultimedia()
     * ─────────────────────
     * Devuelve la cadena de normalización para un Multimedia según su
     * filetype ("video", "audio", "imagen") y los rangos i/f.
     * Los valores de renderizado se dejan como símbolos $KEY$.
     */
    std::string normChainMultimedia(const Multimedia* mm) const;

    /*
     * splitSuffix()
     * ─────────────
     * Genera el fragmento de split para N salidas a partir del label `base`.
     * Ejemplo: splitSuffix("MiId_v", {"ConsA_v","ConsB_v"})
     *   →  "[MiId_v]split=2[MiId_ConsA_v][MiId_ConsB_v]"
     */
    std::string splitSuffix(const std::string& baseLabel,
                            const std::vector<std::string>& outLabels) const;

    /*
     * substituteSymbols()
     * ───────────────────
     * Sustituye todos los tokens $KEY$ dentro de `src` por el valor
     * correspondiente en el mapa `ovs` (OVS de un Spec o DAVS por defecto).
     */
    static std::string substituteSymbols(
        const std::string& src,
        const std::unordered_map<std::string, std::string>& ovs);

    /*
     * resolveLabel()
     * ──────────────
     * Devuelve la etiqueta de salida que debe usarse como INPUT para un
     * consumidor dado.  Si el Stream fuente tiene N > 1 consumidores, se
     * usará la etiqueta de split asignada a `consumerId`; si N = 1 se
     * devuelve la etiqueta base del Stream fuente.
     *
     * suffix = "_v" | "_a"
     */
    std::string resolveLabel(const std::string& sourceId,
                             const std::string& consumerId,
                             const std::string& suffix) const;

    /*
     * applyTransitions()
     * ──────────────────
     * CORRECCIÓN (entrance/walkout): `entrance`/`walkout` se parseaban y
     * serializaban a JSON pero ningún módulo (ni ChainBuilder ni
     * preview_module.py) generaba realmente una cadena `xfade`.
     *
     * Se invoca justo después de buildStreamChain(s), una vez que
     * `s->chain` ya tiene sus etiquetas de salida "_proc_v"/"_proc_a"
     * definidas. Si `s->entrance`/`s->walkout` están definidos, reescribe
     * `s->chain` insertando, antes de las etiquetas finales "_proc_v"/
     * "_proc_a", las transiciones correspondientes:
     *
     *   - entrance: `xfade` (video) + `acrossfade` (audio) contra una
     *     fuente sintética negra/silenciosa, con offset=0 — produce un
     *     efecto de entrada (fundido) usando el filtro `xfade` exigido
     *     por la documentación.
     *   - walkout: mismo mecanismo pero envolviendo el tramo final con
     *     `reverse`/`areverse` (ya disponibles como operaciones generales
     *     en OG) antes y después del `xfade`/`acrossfade`, para lograr el
     *     fundido de salida sin necesitar conocer la duración total de la
     *     secuencia.
     *
     * Formato esperado de `entrance`/`walkout`: "<transition>[:<duration>]"
     * (p.ej. "fade" o "wipeleft:0.75"; duración en segundos, default 1.0).
     * `<transition>` debe ser un nombre válido de
     * https://trac.ffmpeg.org/wiki/Xfade.
     *
     * Nota de alcance: esta implementación funde cada Stream contra una
     * fuente negra/silenciosa propia (no contra el clip vecino real en la
     * secuencia), pues un `xfade` cruzado entre dos Streams de contenido
     * distinto requeriría registrar esa dependencia en countConsumers()
     * (Paso 1) para generar los `split` correspondientes; se deja como
     * extensión futura, documentada aquí explícitamente.
     */
    void applyTransitions(Stream* s);
    // (poblado en countConsumers, usado en resolveLabel y appendSplits)
    std::unordered_map<std::string, std::vector<std::string>> consumerList;
};

#endif // CHAINBUILDER_H
