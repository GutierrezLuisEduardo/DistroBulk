#ifndef VIDEOPROJECT_H
#define VIDEOPROJECT_H

#include <string>
#include <vector>
#include <unordered_map>
#include <unordered_set>

// Forward declarations
class Stream;
class Multimedia;

/*
 * VideoProject
 * ============
 * Registro central del proyecto de video. Toda entidad del RCY
 * (Multimedia y Streams de Rutina) queda registrada aquí para
 * que cualquier otro módulo pueda resolver referencias por id.
 *
 * El módulo de carga y parseo es el único que escribe en esta
 * estructura; los módulos posteriores (montaje, previsualización)
 * sólo la leen.
 */
class VideoProject {
public:
    // ── Colecciones de ids (mantienen el orden de declaración en RCY) ──────
    std::vector<std::string> recursos_multimedia; // ids de Multimedia, orden = índice de input FFMPEG
    std::vector<std::string> elementos_rutina;    // ids de Streams de Rutina, orden de declaración

    // ── Catálogos de acceso rápido ──────────────────────────────────────────
    // k: id del Stream  →  v: puntero al Stream (polimórfico)
    std::unordered_map<std::string, Stream*> elementos;

    // k: path de archivo  →  v: índice de input FFMPEG (-i path)
    std::unordered_map<std::string, int> paths;

    // ── Contador global de inputs FFMPEG ────────────────────────────────────
    int n_inputs = 0;

    // ── Metadatos (CORRECCIÓN: nodo `Metadatos` no estaba implementado) ────
    // `Global`: argumentos [global] pasados directamente antes de los -i
    // (p.ej. "-y -hide_banner"). El resto de claves del nodo `Metadatos`
    // (Titulo, Autor, FechaCreacion, Descripcion, etc.) se escriben como
    // flags `-metadata clave=valor` en CADA salida (ver buildFinalCommands).
    std::string metadatosGlobal;
    std::unordered_map<std::string, std::string> metadatosFields;

    VideoProject() = default;
    ~VideoProject();   // libera los Stream* en elementos

    // ── Helpers de registro ─────────────────────────────────────────────────

    /*
     * Registra un Stream en `elementos` y en la colección indicada.
     * Lanza std::runtime_error si el id ya existe (unicidad obligatoria).
     */
    void registrarStream(Stream* s, std::vector<std::string>& coleccion);

    /*
     * Registra un path de Multimedia y devuelve el índice asignado.
     * Lanza si el path ya fue registrado (un path = un Multimedia).
     */
    int registrarPath(const std::string& path);

    /*
     * Devuelve un puntero al Stream con el id dado.
     * Lanza std::out_of_range si no existe.
     */
    Stream* getStream(const std::string& id) const;

    /*
     * Devuelve true si el id corresponde a un Multimedia.
     */
    bool esMultimedia(const std::string& id) const;
};

#endif // VIDEOPROJECT_H
