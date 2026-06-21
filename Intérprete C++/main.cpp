#include <fstream>
#include <filesystem>

/*
 * main.cpp
 * ========
 * Punto de entrada del intérprete DistroBulk.
 * Orquesta:
 *   1. Módulo de Carga y Parseo (Loader)
 *   2. Módulo de Montaje de Cadenas (ChainBuilder), que a su vez invoca
 *      —POR CADA Stream, ANTES de ensamblar el filter_graph— al Módulo
 *      Intermediario Montaje-Previsualización (PreviewBridge), el cual
 *      invoca internamente el Módulo de Previsualización Python/PyQt5.
 *
 * CORRECCIÓN (orden de ejecución): la arquitectura documentada especifica
 * que, dentro de la iteración de Streams del módulo de montaje, cada
 * Stream se envía al módulo intermediario (pasos 3) ANTES de ensamblar el
 * `filter_graph`, escribir `./composicion*.txt` y construir los comandos
 * finales (pasos 4→5→6). Antes, main.cpp llamaba primero a
 * `ChainBuilder::build()` completo (que ya escribía esos archivos y
 * construía `finalCommands` con la chain "cruda") y SÓLO DESPUÉS recorría
 * los Streams llamando `PreviewBridge::processStream()`; los archivos y
 * comandos finales nunca reflejaban los parámetros elegidos en la GUI.
 *
 * Ahora se pasa un callback a `ChainBuilder::build()` que invoca
 * `PreviewBridge::processStream()` para cada Stream en el mismo punto de
 * la iteración en que la documentación lo especifica.
 *
 * Compilar (ejemplo con g++):
 *   g++ -std=c++17 main.cpp VideoProject.cpp Stream.cpp Spec.cpp \
 *       Loader.cpp ChainBuilder.cpp PreviewBridge.cpp             \
 *       -lyaml-cpp -o distrobulk
 */

#include <iostream>
#include "Loader.h"
#include "ChainBuilder.h"
#include "PreviewBridge.h"

int main(int argc, char* argv[]) {
    if (argc < 3) {
        std::cerr << "Uso: distrobulk <rutina.yaml> <catalogo/operaciones.json>\n";
        return 1;
    }

    const std::string rcyPath     = argv[1];
    const std::string catalogPath = argv[2];

    try {
        // ── 1. Carga y parseo ───────────────────────────────────────────────
        Loader loader;
        loader.load(rcyPath, catalogPath);

        VideoProject& vp    = loader.getProject();
        SpecQueue&    specs = loader.getSpecs();

        std::cout << "=== DistroBulk — Carga completada ===\n";
        std::cout << "Recursos Multimedia : " << vp.recursos_multimedia.size() << "\n";
        std::cout << "Streams de Rutina   : " << vp.elementos_rutina.size()    << "\n";
        std::cout << "Specs de salida     : " << specs.size()
                  << (specs.empty() ? " (se usarán defaults DAVS)" : "") << "\n\n";

        // ── 2 y 3. Montaje de cadenas + previsualización POR STREAM ─────────
        // Para cada Stream que se somete a la interfaz de previsualización,
        // se obtiene su `chain` definitiva ANTES de que ChainBuilder
        // ensamble el filter_graph, escriba composicion*.txt y construya
        // finalCommands (ver nota de CORRECCIÓN arriba).
        ChainBuilder  builder(vp, specs);
        PreviewBridge bridge(vp, specs);

        std::cout << "=== Montaje + previsualización interactiva ===\n";

        builder.build([&](Stream* s) {
            std::cout << "  [Previsualizando] " << s->id << " ... ";
            bridge.processStream(s);
            std::cout << "OK\n";
        });

        std::cout << "\n=== Montaje y previsualización completados ===\n";
        std::cout << "filter_graph final (con parámetros reales) escrito en ./composicion.txt\n";
        std::cout << "Comandos FFMPEG finales disponibles en builder.getCommands()\n";


        // ── 4. Guardar los comandos finales en disco ────────────────────────
        // Un archivo .sh ejecutable por cada Spec (o uno solo si no hay Specs),
        // con el mismo nombre/orden que usa internamente buildFinalCommands().
        const auto& commands = builder.getCommands();

        for (size_t i = 0; i < commands.size(); ++i) {
            const std::string specId = (i < specs.size()) ? specs[i].id : "default";
            const std::string outPath = "./comando_" + specId + ".sh";

            std::ofstream out(outPath);
            if (!out)
                throw std::runtime_error("No se pudo escribir " + outPath);

            out << "#!/bin/sh\n" << commands[i] << "\n";
            out.close();

            // Permisos de ejecución (rwxr-xr-x)
            std::filesystem::permissions(
                outPath,
                std::filesystem::perms::owner_all |
                std::filesystem::perms::group_read | std::filesystem::perms::group_exec |
                std::filesystem::perms::others_read | std::filesystem::perms::others_exec
            );

            std::cout << "  Comando guardado: " << outPath << "\n";
        }

        std::cout << "\nPara ejecutar el render: ./comando_<spec_id>.sh\n";

    } catch (const YAML::Exception& e) {
        std::cerr << "[Error YAML] " << e.what() << "\n";
        return 2;
    } catch (const std::exception& e) {
        std::cerr << "[Error] " << e.what() << "\n";
        return 3;
    }

    return 0;
}
