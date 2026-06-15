# DistroBulk

`Última modificación: 15/06/2026`


# Configuración de salida

En el intérprete existe un mapa con las siguientes configuraciones por default:

| Especificación | Valor por defecto | Descripción | 
|-|-|-|
| NCHANNELS | 2 | Número de canales de audio |
| ACODEC| aac | Códec del audio |
| VCODEC| libx264 | Códec del video |
| FPS | 30 | Tasa fija de cuadros por segundo del video |
| SAMPLERATE| 48k | Tasa de muestreo del audio |
| WIDTH | 1920 | Alto del video |
| HEIGHT| 1080 | Ancho del video |
| COLORSPACE| b709| Espacio de color del video |
| CONTAINER | mkv | Contenedor de video |
| LUFS| -14 | Lufs de sonido |
| BITRATE | 400k | Bitrate de video |

Estas configuraciones se verán sobreescritas cuando se parseen las `Specs` (dentro del apartado de `Salidas`) de la rutina, adquiriendo el valor correspondiente (de haberlo).



# Stream

Representa una secuencia A/V dentro de la cadena de composición.

Las operaciones por aplicar a dicha secuencia, se encuentran bajo `apply` y deben corresponder a las del catálogo JSON de operaciones.

Tiene una `id` para componer su ___procedencia___.

La ___precedencia___ que puede adquirir es en función de su tipo, pero siempre consiste en una secuencia A/V y puede especificarse el rango bajo el que se operará (duración de la secuencia correspondiente al `Stream`) con `i` y `f`.

| Caso | Lógica |
|-|-|
| Ni `i` ni `f` especificados | Toda la secuencia |
| Sólo `i` | Desde `i` hasta el final |
| Sólo `f` | Desde el inicio hasta `f` |
| `i` y `f` especificados | Desde `i` hasta `f` |

Pueden especificarse transiciones `entrance` y `walkout` para la entrada y salida de la secuencia correspondiente al `Stream` dentro de la composición, estas deben ser correspondientes a las de [xfade](https://trac.ffmpeg.org/wiki/Xfade)



# Recursos

Apartado contenedor de distintos tipos de recursos que se utilizarán a lo largo de la composición:
- `Multimedia` (subtipo de `Stream`): imagen, video, audio.
- `Otros` (no es `Stream`): pista ASS de subtítulos, luts3d, vectores, etc.

## Multimedia

`Stream` con precedencia de archivo (especificado por `path` y de tipo `filetype`, para audio, imagen o video).

Su `index` será utilizado para indicar la posición del archivo dentro de la cadena de inputs.

De acuerdo con su `filetype`, se someterá a distintas cadenas que resulten en un video.

| `filetype` | Uso de `i` y `f` | Resultado |
| - | - | - |
| Audio | Rango a usar del audio | Video de duración `f`-`i` del audio |
| Imagen | Duración de video | Video de duración `f`-`i` de la imagen estática |
| Video | Rango a usar del video | Clip del video entre `i` y `f` |

Todo video resultante será normalizado de acuerdo a las configuraciones de salida de la rutina.



# Rutina

Apartado contenedor de distintos tipos de `Streams` con precedencia de todo tipo de `Streams` 

## Segmento

`Stream` contenedor de otros `Streams`. De manera semiótica es el inicio de una sección de la composición final.

Tiene un `subject`, que apunta al `Stream` del que toma precedencia. 

## Etapa

`Stream` que de manera semiótica es la unidad de operación sobre determinada secuencia A/V.

Tiene un `subject`, que apunta al `Stream` del que toma precedencia. 

## Disposal

Puede aplicar exclusivamente una operación y esta debe ser de tipo `Disposal`. Debe contener al menos dos Streams. Si incluye el atributo `keep_audio` este será una lista con id's de los Stream de los que conservará el audio (si vacío, ninguno conserva audio). Su precedencia son las id de los Streams que contiene.

## Mask

Puede aplicar exclusivamente una operación y esta debe ser de tipo `Mask`. Debe contener al menos dos Streams. Contiene también el atributo "masksrc", que toma cualquier otro Stream previamente declarado como la capa de configuración de máscara entre los =<2 elementos contenidos. Bajo "keep_audio" la lista con id's de los Stream de los que conservará el audio (si vacío, todos conservan audio). Su precedencia son las id de los Streams que contiene.

Tanto `Segmento` como `Disposal` y `Mask` pueden contener. Todo Stream dentro de la Rutina puede ser contenido.

### Otros apartados:
- Salidas: Configuraciones de renderizado para distintas salidas a partir de una sola composición de filtros. DE UNA SOLA COMPOSICIÓN PUEDEN RESULTAR VARIOS VIDEOS.
- Metadatos: Detalles técnicos e información importante sobre derechos, etiquetas, descripción, geo-locación, fecha, etc. a ser escritos en el contenedor. 

# Metadatos
Al final del montaje, se escriben los metadatos dentro del contenedor de c/salida.

# Montaje de cadenas en la composición de Streams 
---

Versa totalmente en el principio de mapeos entre streams de FFMPEG, así como de su sintaxis para montar 'filter chains'. En esencia son mapeos que se especifican dentro del archivo YAML (se utiliza YAML por su naturaleza declarativa y facilidad de lectura) como conexiones entre Streams indicando una precedencia (particular para c/tipo de Stream pero en general involucran la id del Stream de origen) y una procedencia (Para c/Stream un Split de `n` salidas para `n` nuevas composiciones que les tengan como precedencia).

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

La variedad de filtros de A/V implementados están incluidos en FFMPEG.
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
7. Montar cadena completa de renderizado para c/preset de salida, lista para 



# Glosario
- Precedencia: Entiéndase el origen de la secuencia A/V de que se trata. *
- Procedencia: Entiéndase destino(s) de la secuencia A/V de que se trata. *
- Orígenes: Entiéndase los paths a todo archivo involucrado en la composición de la que toma precedencia un `Stream`
- A/V: Audio y video.
- RCY: Rutina de contenido de YAML.

<sub>\* Todo `Stream` que requiera reutilizar determinada secuencia A/V ya compuesta por un `Stream` previamente declarado en la RCY, tiene a dicho `Stream` de origen como precedencia y, por ello, el `Stream` que reutiliza la secuencia es procedencia de su precedencia.<br>Hay una excepción importante en el caso de los `Stream` tipo `Multimedia`, pues su precedencia es un archivo, aún así, su secuencia A/V es reutilizable.</sub>

# A futuro

Los nombres de los tipos de `Streams` llegan a ser meramente simbólicos en muchos de los casos, pero eso es por ahora. A futuro, tan solo con la idea de un sistema gestor de rutinas, networks y creadores, será notable la utilidad de estos nombres y de la propiedad declarativa de las RCY (usos a futuro para la trazabilidad y estructuración de análisis de rutinas).