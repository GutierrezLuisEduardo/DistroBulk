#include "VideoProject.h"
#include "Stream.h"
#include <stdexcept>

VideoProject::~VideoProject() {
    for (auto& [id, ptr] : elementos)
        delete ptr;
}

void VideoProject::registrarStream(Stream* s, std::vector<std::string>& coleccion) {
    if (elementos.count(s->id))
        throw std::runtime_error("ID duplicado: \"" + s->id + "\"");
    coleccion.push_back(s->id);
    elementos.emplace(s->id, s);
}

int VideoProject::registrarPath(const std::string& path) {
    auto [it, inserted] = paths.emplace(path, n_inputs);
    if (!inserted)
        throw std::runtime_error("Path duplicado en Recursos: \"" + path + "\"");
    return n_inputs++;
}

Stream* VideoProject::getStream(const std::string& id) const {
    auto it = elementos.find(id);
    if (it == elementos.end())
        throw std::out_of_range("Stream no encontrado: \"" + id + "\"");
    return it->second;
}

bool VideoProject::esMultimedia(const std::string& id) const {
    // Los ids de Multimedia están en la colección dedicada
    for (const auto& mid : recursos_multimedia)
        if (mid == id) return true;
    return false;
}
