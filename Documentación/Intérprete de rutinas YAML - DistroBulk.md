# Intérprete de rutinas YAML - DistroBulk
Última modificación: 13/06/26

# Objetivo
Intérprete procesador de RCY para el montaje de cadenas de composición de FFMPEG que automaticen la producción de contenidos audiovisuales.


# Funcionalidades

1. Validar estructura de rutina RCY.
2. Construir comandos para composiciones de distintos tipos de Stream.
4. Permitir la previsualización parámetros de composición audiovisual en todo tipo de Stream instancia de un RCY.
5. Habilitar compatibilidad con un catálogo para gestionar compatibilidad con:
   - operaciones
   - interfaces
   - presets de salida

# Restricciones

1. Uso de librería `<yaml-cpp/yaml.h>` para el análisis de archivos YAML
2. Uso de librería `` para el análisis de archivos JSON
3. `ffplay` para renderizado veloz de previsualización (uso de ultrafast, 20fps, bajo muestreo de audio).
4. Nuevos filtros deben ser conjuntos de filtros existentes en FFMPEG.
5. Catálogo `json` de interfaces, con campos adecuados para parámetros requeridos por los distintos tipos de operaciones.
6. Interfaz `PyQt5` dinámica, carga una interfaz del catálogo bajo demanda.
7. Elementos de interfaz adecuados al tipo de parámetro requerido, que contemple:
   - Valor por defecto.
   - Tipo (lista desplegable, campo de texto, path, etc).
   - Opcional o no.
   - Mutua exclusión con otro parámetro.
8. Intérprete RCY, lectores de YAML y de catálogos e interfaz, deben ser módulos independientes.


# Reglas de Negocio

- Una `Etapa` no puede contener otros elementos.
- Una `Mask` o `Disposal` debe contener al menos dos elementos.
- `Mask` debe tener atributo `mask` obligatorio.
- `Specs` deben sobreescribir los presets por defecto.


- Bajo `apply` sólo pueden ingresarse operaciones
- Toda operación debe corresponder a una entrada en el catálogo de interfaces


- El orden de filtros de colorimetría debe respetar la secuencia definida (eq → exposure → hue → LUT → colorspace).

# Glosario

- RCY: Rutina de Contenido YAML*


\* Por su naturaleza declarativa, compactitud y mejor experiencia al escribir una rutina