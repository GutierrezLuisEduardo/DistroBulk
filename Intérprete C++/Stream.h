#ifndef STREAM_H
#define STREAM_H

#include <string>
#include <vector>
#include <unordered_set>
#include <yaml-cpp/yaml.h>
#include "Settings.h"

// Forward declaration
class VideoProject;

/*
 * Operations
 * ==========
 * Contiene la secuencia de nombres de operaciones que se aplicarán
 * al Stream (leídas del campo `apply` del RCY) y el puntero al
 * conjunto de operaciones válidas para ese tipo de Stream.
 *
 * Si `apply` está vacío o ausente, sequence = {"null"}.
 */
struct Operations {
    std::vector<std::string> sequence = {"null"};
    const std::unordered_set<std::string>* validSet = nullptr; // &OG, &OM o &OD

    /*
     * Valida que todas las operaciones en `sequence` pertenezcan
     * al catálogo de operaciones y al conjunto válido de este tipo.
     * Lanza std::runtime_error en caso contrario.
     */
    void validate(const std::unordered_set<std::string>& catalog) const;
};


/*
 * Stream (clase base)
 * ===================
 * Representa una secuencia A/V dentro del filter_graph.
 *
 * Atributos comunes a todos los tipos de Stream:
 *   id        – alfanumérico, único y obligatorio.
 *   i, f      – inicio y fin del rango a operar (cadena vacía = no especificado).
 *   entrance  – transición de entrada (xfade); vacío = sin transición.
 *   walkout   – transición de salida (xfade); vacío = sin transición.
 *   apply     – secuencia de operaciones + puntero al conjunto válido.
 *   chain     – cadena de composición FFMPEG resultante (escrita por el módulo de montaje).
 *   vP        – puntero al VideoProject que gestiona el proyecto.
 */
class Stream {
public:
    std::string id;
    std::string i, f;
    std::string entrance, walkout;
    Operations  apply;
    std::string chain;           // llenado por el módulo de montaje
    VideoProject* vP;

    explicit Stream(VideoProject* vdpj) : vP(vdpj) {}
    virtual ~Stream() = default;

    /*
     * parse()
     * -------
     * Lee los campos comunes de un nodo YAML de Stream.
     * Las subclases deben llamar Stream::parse() y luego leer sus propios campos.
     * Lanza YAML::Exception o std::runtime_error ante errores de estructura.
     */
    virtual void parse(const YAML::Node& n);

    /*
     * getPrecedence()
     * ---------------
     * Devuelve la lista de ids de los Streams de los que este Stream toma precedencia.
     * Determina qué etiquetas de entrada se usan en la cadena FFMPEG.
     */
    virtual std::vector<std::string> getPrecedence() const = 0;

protected:
    /*
     * Parsea el campo `apply` y llena operations.sequence.
     * Si el nodo no tiene `apply` o está vacío, deja sequence = {"null"}.
     */
    void parseApply(const YAML::Node& n);

    /*
     * Valida que el id sea alfanumérico [A-Za-z0-9] y no vacío.
     */
    static void validateId(const std::string& id, const YAML::Mark& mark);
};


/*
 * Multimedia
 * ==========
 * Stream cuya precedencia es un archivo (audio, imagen o video).
 *
 * El campo `index` indica la posición de su path en la lista de inputs
 * del comando FFMPEG (-i path_0 -i path_1 ...) y se asigna en orden
 * de declaración dentro del nodo Recursos.
 *
 * Normalización:
 *   Audio  → genera video de duración (f-i) del audio.
 *   Imagen → genera video de duración (f-i) de la imagen estática.
 *   Video  → clip entre i y f.
 * La cadena de normalización se monta en el módulo de montaje.
 */
class Multimedia : public Stream {
public:
    std::string filetype; // "audio" | "imagen" | "video"
    std::string path;
    int         index;    // posición en inputs de FFMPEG

    // CORRECCIÓN: `input_opts` no existía como campo de Multimedia.
    // Argumentos que antecederán a este input en la cadena final, p.ej.
    // "-itsoffset 2.5" o "-stream_loop -1", parseados directamente de RCY.
    std::string input_opts;

    explicit Multimedia(VideoProject* vdpj, int idx)
        : Stream(vdpj), index(idx) {}

    void parse(const YAML::Node& n) override;

    std::vector<std::string> getPrecedence() const override {
        return {path}; // la precedencia de Multimedia es su archivo
    }
};


/*
 * Etapa
 * =====
 * Unidad básica de operación. No puede contener otros Streams.
 * Su precedencia es `subject` (id de otro Stream).
 *
 * Herencia desde Segmento:
 *   Si no tiene `subject` propio, hereda el del Segmento contenedor.
 *   Si además no tiene `i`/`f`, también los hereda del Segmento.
 */
class Etapa : public Stream {
public:
    Stream* subject = nullptr; // resuelto tras el parseo inicial

    explicit Etapa(VideoProject* vdpj) : Stream(vdpj) {}

    void parse(const YAML::Node& n) override;

    /*
     * resolveSubject()
     * ----------------
     * Resuelve el puntero `subject` consultando vP->elementos.
     * Debe llamarse después de que el Segmento contenedor haya
     * propagado su subject a las Etapas sin subject propio.
     */
    void resolveSubject(const std::string& subjectId);

    std::vector<std::string> getPrecedence() const override {
        return subject ? std::vector<std::string>{subject->id}
                       : std::vector<std::string>{};
    }

    std::string rawSubjectId; // id en texto crudo, antes de resolución
};


/*
 * Segmento
 * ========
 * Contenedor semántico de Streams. Tiene un `subject` propio.
 * Las Etapas contenidas sin `subject` heredan el del Segmento;
 * si además carecen de `i`/`f`, también los heredan.
 *
 * Puede contener: Etapa, Disposal, Mask (y otros Segmento de forma anidada).
 */
class Segmento : public Stream {
public:
    Stream*                   subject  = nullptr;
    std::vector<std::string>  contenido;            // ids de Streams hijos en orden

    explicit Segmento(VideoProject* vdpj) : Stream(vdpj) {}

    void parse(const YAML::Node& n) override;

    std::vector<std::string> getPrecedence() const override {
        return subject ? std::vector<std::string>{subject->id}
                       : std::vector<std::string>{};
    }

    std::string rawSubjectId;
};


/*
 * CompStream (clase intermedia)
 * =============================
 * Base para Disposal y Mask: Streams cuya precedencia son los Streams
 * que contienen (dos como mínimo).
 *
 * `inputs` mantiene el orden de declaración de los hijos, que determina
 * el orden de las etiquetas de entrada en la cadena FFMPEG.
 */
class CompStream : public Stream {
public:
    std::vector<std::string> inputs;       // ids de Streams hijos
    Stream*                  master_clip = nullptr; // id del Stream que comanda la duración
    std::vector<std::string> keep_audio;   // ids de hijos cuyo audio se conserva

    explicit CompStream(VideoProject* vdpj) : Stream(vdpj) {}

    std::vector<std::string> getPrecedence() const override {
        return inputs;
    }

    std::string rawMasterClipId; // id en texto crudo, antes de resolución
};


/*
 * Disposal
 * ========
 * Distribución espacial de dos o más Streams reproducidos simultáneamente.
 * Bajo `apply` debe haber exactamente UNA operación de tipo OD (xstack, overlay).
 *
 * Control de duración: master_clip designa qué hijo comanda la duración.
 *   Si no se especifica, la duración es la del primer hijo.
 * Control de audio: keep_audio lista los ids de hijos cuyo audio se conserva.
 *   Ausente → se conservan todos. Presente y vacío → ninguno.
 */
class Disposal : public CompStream {
public:
    explicit Disposal(VideoProject* vdpj) : CompStream(vdpj) {}

    void parse(const YAML::Node& n) override;
};


/*
 * Mask
 * ====
 * Composición por capas de dos o más Streams reproducidos simultáneamente.
 * Bajo `apply` debe haber exactamente UNA operación de tipo OM (maskedmerge).
 *
 * `masksrc` es obligatorio: referencia a un Multimedia que actúa como máscara.
 * Control de duración y audio: igual que Disposal.
 */
class Mask : public CompStream {
public:
    Stream* masksrc = nullptr; // Multimedia usado como máscara

    explicit Mask(VideoProject* vdpj) : CompStream(vdpj) {}

    void parse(const YAML::Node& n) override;

    std::string rawMasksrcId;
};

#endif // STREAM_H
