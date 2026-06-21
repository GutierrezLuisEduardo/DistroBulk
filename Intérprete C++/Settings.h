#ifndef SETTINGS_H
#define SETTINGS_H

#include <string>
#include <unordered_map>
#include <unordered_set>

/*
 * Settings
 * ========
 * Valores por defecto de renderizado (DAVS) y conjuntos de operaciones
 * válidas por tipo de Stream.  El módulo de carga usa los conjuntos para
 * validar el campo `apply` de cada Stream contra el catálogo JSON.
 *
 * Los Specs del RCY sobreescriben entradas de DAVS en tiempo de parseo.
 */

// ── Configuraciones A/V por defecto ────────────────────────────────────────
// Claves: símbolos $KEY$ usados en las cadenas del catálogo y del filter_graph.
inline const std::unordered_map<std::string, std::string> DAVS = {
    {"NCHANNELS",   "2"},
    {"ACODEC",      "aac"},
    {"VCODEC",      "libx264"},
    {"FPS",         "30"},
    {"SAMPLERATE",  "48000"},
    {"WIDTH",       "1920"},
    {"HEIGHT",      "1080"},
    {"COLORSPACE",  "bt709"},
    {"CONTAINER",   "mkv"},
    {"LUFS",        "-14"},
    {"BITRATE",     "400k"},
};

// ── Conjuntos de operaciones por tipo de Stream ─────────────────────────────
// OG: Generales (Etapa, Segmento, Multimedia)
inline const std::unordered_set<std::string> OG = {
    "eq","exposure","hue","selectivecolor","colortemperature","lut3d",
    "tmix","blend","colorchannelmixer","geq","vignette","colorize",
    "vibrance","monochrome","negate","chromakey","avgblur","bilateral",
    "dblur","gblur","smartblur","unsharp","varblur","crop","scale",
    "pad","rotate","transpose","trim","atrim","fade","afade","setpts",
    "asetpts","loop","aloop","null","anull","reverse","areverse",
};

// OM: operaciones exclusivas de Mask
inline const std::unordered_set<std::string> OM = {
    "maskedmerge",
};

// OD: operaciones exclusivas de Disposal
inline const std::unordered_set<std::string> OD = {
    "overlay","xstack",
};

#endif // SETTINGS_H
