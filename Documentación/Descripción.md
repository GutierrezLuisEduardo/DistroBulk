# DBLK

Última modificación: 13/06/2026

# Configuración de salida

En el intérprete existe un mapa con las siguientes configuraciones por default:

- NCHANNELS (2 canales de audio)
- ACODEC (aac)
- VCODEC (libx264)
- FPS (tasa fija de 30 FPS)
- SAMPLERATE (48k tasa de muestreo del audio)
- WIDTH (ancho 1920)
- HEIGHT (alto 1080)
- COLORSPACE (espacio de color bt709)
- CONTAINER (mkv)
- LUFS (-14)
- BITRATE (400k bitrate de video)

Estas configuraciones se verán sobreescritas cuando se parseen las Specs (dentro del apartado de Salidas) de la rutina, adquiriendo el valor correspondiente (de haberlo).

# Recursos

Dentro de este apartado se especifican todos los recursos a utilizarse dentro de la composición, como imágenes, audios y/o videos bajo Streams Multimedia.

También se pueden especificar Otros (subtítulos ASS, luts3d, vectores, etc).

# Rutina


## Stream

Entidad conformada por los siguientes atributos: `id, apply, i, f, entrance, walkout`.
Representa un stream de audio y video que contempla un conjunto de operaciones aplicables a sí. Tiene precedencia.

---
**Streams especificados bajo apartado Recursos**
---

## Multimedia

Stream con ruta especificada que puede ser de tipo audio, video o imagen.

Su precedencia tiene la particularidad de ser un 0-based index que indica la posición, dentro de la cadena de inputs, en que será incluido el path de su archivo.

El tipo de multimedia será tratada para obtener, en cualquiera de los casos, un video.

| Tipo | Uso de `i` y `f` | Resultado |
| - | - | - |
| Audio | Rango a usar del audio | Video de duración `f`-`i` del audio |
| Imagen | Duración de video | Video de duración `f`-`i` de la imagen estática |
| Video | Rango a usar del video | Clip del video entre `i` y `f` |

Todo video resultante será normalizado de acuerdo a las configuraciones de salida de la rutina.

---
**Streams especificados bajo apartado Rutina**
---

## `Segmento` 

> Pareciera que las diferencias con `Etapa` son mínimas pero su rol es denotar de manera semántica el inicio de una sección de la rutina, así como usos a futuro para la trazabilidad y estructuración de análisis de rutinas.

Contenedor que toma como precedencia un "subject", el id de cualquier Stream anteriormente declarado y del tomará stream, generalmente de Multimedia. 

## `Etapa` 

Su principal diferencia con `Segmento`: la `Etapa` es la forma mínima de representar una operación de A/V sobre un stream. Es su única función. No puede contener. Su precedencia también es el subject.

## `Disposal`

Puede aplicar exclusivamente una operación y esta debe ser de tipo `Disposal`. Debe contener al menos dos Streams. Bajo "keep_audio" la lista con id's de los Stream de los que conservará el audio (si vacío, todos conservan audio). Su precedencia son las id de los Streams que contiene.

## `Mask`

Puede aplicar exclusivamente una operación y esta debe ser de tipo `Mask`. Debe contener al menos dos Streams. Contiene también el atributo "masksrc", que toma cualquier otro Stream previamente declarado como la capa de configuración de máscara entre los =<2 elementos contenidos. Bajo "keep_audio" la lista con id's de los Stream de los que conservará el audio (si vacío, todos conservan audio). Su precedencia son las id de los Streams que contiene.

Tanto `Segmento` como `Disposal` y `Mask` pueden contener. Todo Stream dentro de la Rutina puede ser contenido.

### Otros apartados:
- Salidas: Configuraciones de renderizado para distintas salidas a partir de una sola composición de filtros. DE UNA SOLA COMPOSICIÓN PUEDEN RESULTAR VARIOS VIDEOS.
- Metadatos: Detalles técnicos e información importante sobre derechos, etiquetas, descripción, geo-locación, fecha, etc. a ser escritos en el contenedor. 

# Metadatos
Al final del montaje, se escriben los metadatos dentro del contenedor de c/salida.

---
# Montaje de cadenas en la composición de Streams 
---

Versa totalmente en el principio de mapeos entre streams de FFMPEG, así como de su sintaxis para montar 'filter chains'. En esencia son mapeos que se especifican dentro del archivo YAML (se utiliza YAML por su naturaleza declarativa y facilidad de lectura) como conexiones entre Streams indicando una precedencia (particular para c/tipo de Stream pero en general involucran la id del Stream de origen) y una procedencia (Para c/Stream un Split de `n` salidas para `n` nuevas composiciones que lo tengan como precedencia).

## Cadenas de Streams (Sintaxis)
  - Multimedia:
    - Operaciones de 'apply': "[$index$:v]operacion1=opt1=val1:opt2=val2;operacion2=opt1=val1:opt2=val2[$id$_v];[$index$:a]operacion1=opt1=val1:opt2=val2;operacion2=opt1=val1:opt2=val2[$id$_a]"
    - Split (para 2 procedencias de id 'salida1' y 'salida2'): "[$id$_v]split=2[$id$salida1_v][$id$salida2_v];[$id$_a]split=2[$id$salida1_a][$id$salida2_a]"

  - Etapa y Segmento:
    - Operaciones de 'apply': "[$subject_id$_v]operacion1=opt1=val1:opt2=val2;operacion2=opt1=val1:opt2=val2[$id$_v];[$subject_id$_a]operacion1=opt1=val1:opt2=val2;operacion2=opt1=val1:opt2=val2[$id$_a]"
    - Split (para 2 procedencias de id 'salida1' y 'salida2'): "[$id$_v]split=2[$id$salida1_v][$id$salida2_v];[$id$_a]split=2[$id$salida1_a][$id$salida2_a]"
    \* En el caso de Segmento son 'n' procedencias, para 'n' Etapas contenidas sin subject propio.

  - Disposal y Mask:
    - Operaciones de 'apply' para 2 elementos contenidos: "[$contained_stream1_id$_v][$contained_stream2_id$_v]operacion_de_disposal=opt1[$id$_v];[$contained_stream1_id$_a][$contained_stream2_id$_a]operacion_de_merge_de_audio=opt1=val1:opt2=val2[$id$_a]"
    - Split (para 2 procedencias de id 'salida1' y 'salida2', es decir dos streams con esas id que requieren del Disposal/Mask): "[$id$_v]split=2[$id$salida1_v][$id$salida2_v];[$id$_a]split=2[$id$salida1_a][$id$salida2_a]"

## Cadena general

La variedad de filtros de audio y video implementados están incluidos en FFMPEG.
El sistema permite previsualizar los parámetros de cada filtro a través de la interfaz.

Dicha interfaz tiene especificado qué elementos de GUI cargar para cada filtro implementado en el intérprete. Al cabo del montaje de cadena de cada Stream se obtiene, tras haber previsualizado los ajustes, la sección de filter_complex correspondiente a dicho Stream. 

Notar que hay varios filtros que precisan de cierta información de salida, p.ej el caso del Alto o el Ancho en el filtro 'scale'

La composición de cadena para `Etapa` es simple toda vez que no contiene otros Streams, pero en el caso de Streams contenedores esto es un problema.

En general este es el flujo del intérprete:
1. Cargar el archivo YAML
2. Cargar los presets de salida
3. Cargar Recursos y sus Streams 
4. Normalizar Recursos
5. Cargar Rutina y sus Streams
6. Aplicar operaciones de Streams, montando cadena y previsualizando
7. Montar cadena completa de renderizado para c/preset de salida, lista para FFMPEG