# DistroBulk

`Última modificación: 15/06/2026`



# Salidas

Apartado de distintas configuraciones de renderizado para la misma composición.

En el intérprete existe un mapa con las siguientes configuraciones por default:

| Especificación | Valor por defecto | Descripción |
|-|-|-|
| `NCHANNELS` | 2 | Número de canales de audio |
| `ACODEC` | aac | Códec del audio |
| `VCODEC` | libx264 | Códec del video |
| `FPS` | 30 | Tasa fija de cuadros por segundo del video |
| `SAMPLERATE` | 48k | Tasa de muestreo del audio |
| `WIDTH` | 1920 | Alto del video |
| `HEIGHT` | 1080 | Ancho del video |
| `COLORSPACE` | b709| Espacio de color del video |
| `CONTAINER` | mkv | Contenedor de video |
| `LUFS` | -14 | LUFS de sonido |
| `BITRATE` | 400k | Bitrate de video |

Estas configuraciones se verán sobreescritas cuando se parseen las `Specs` (dentro del apartado de `Salidas`) de la rutina, adquiriendo el valor correspondiente (de haberlo).

## Specs

Tienen un `id`, un `type` (si es de Video, Audio o A/V), y hasta una entrada para cada uno de los siguientes atributos: `NCHANNELS` (INT), `ACODEC` (STR), `VCODEC` (STR), `FPS` (INT), `SAMPLERATE` (INT), `WIDTH` (INT), `HEIGHT` (INT), `COLORSPACE` (STR), `CONTAINER` (STR), `LUFS` (INT), `BITRATE` (STR).



# Metadatos

Apartado de distintos aspectos y detalles técnicos sobre derechos de uso y autoría, etiquetas, descripción del material audiovisual, geolocación, fecha, etc.

Al final del montaje, se escriben los metadatos dentro del contenedor de c/salida.

```YAML
Metadatos:
  Titulo: "Edición De Prueba"
  Autor: "DistroBulk"
  FechaCreacion: "2025-07-21"
  Descripcion: "Edición de prueba para la fase de desarrollo del intérprete"
```

---



# Superclase Stream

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

Apartado contenedor de distintos tipos de `Stream` con precedencia de todo tipo de `Stream` 

## Segmento

`Stream` contenedor de otros `Stream`. De manera semántica es el inicio de una sección de la composición final.

Tiene un `subject`, que apunta al `Stream` del que toma precedencia.

## Etapa

`Stream` que de manera semántica es la unidad de operación sobre determinada secuencia A/V.

Tiene un `subject`, que apunta al `Stream` del que toma precedencia.

## Disposal

`Stream` contenedor de dos (mínimo) o más `Stream` (y estos constituyen su precedencia), de manera semántica es la distribución espacial de distintas secuencias A/V que se reproducen simultáneamente.

Tiene `inputs`, un arreglo con las `id` de sus `Stream` de precedencia.

Bajo su `apply` debe haber exclusivamente una operación y debe ser de tipo `Disposal`.

Con el manejo de varias secuencias A/V puede haber varias pistas de audio reproduciéndose al mismo tiempo, para controlar cuáles conservar, bajo `keep_audio` pueden enlistarse los `id`de aquellos `Stream` contenidos de los que se desee conservar el audio.

Si no se especifica `keep_audio`, se mantendrán todas las pistas de audio.

Si se especifica `keep_audio` y está vacío, ninguna pista será conservada.

## Mask

`Stream` contenedor de dos (mínimo) o más `Stream` (y estos constituyen su precedencia), de manera semántica es la disposición por capas de distintas secuencias A/V que se reproducen simultáneamente.

Tiene `inputs`, un arreglo con las `id` de sus `Stream` de precedencia.

Bajo su `apply` debe haber exclusivamente una operación y debe ser de tipo `Mask`.

Con el manejo de varias secuencias A/V puede haber varias pistas de audio reproduciéndose al mismo tiempo, para controlar cuáles conservar, bajo `keep_audio` pueden enlistarse los `id` de aquellos `Stream` contenidos de los que se desee conservar el audio.

Si no se especifica `keep_audio`, se mantendrán todas las pistas de audio.

Si se especifica `keep_audio` y está vacío, ninguna pista será conservada.

---

Tanto `Segmento` como `Disposal` y `Mask` pueden contener. Todo `Stream` dentro de la Rutina puede ser contenido.



# Montaje de cadenas de cada Stream

La cadena de composición de cada `Stream` está secuencialmente conectada desde un origen (gracias a precedencia/procedencia con los demás `Stream`).

La habilidad de reutilizar determinada secuencia A/V de un `Stream` previamente declarado, tomándola como precedencia desde un nuevo `Stream`, se consigue a través de los `Split`, que en FFMPEG generan "copias" que permiten divergir en distintas composiciones a partir de la misma secuencia A/V.

En el intérprete, sabiendo que $n$ `Stream` toman como precedencia a determinado `Stream` (a través de la `id`), debe generarse un `Split` de $n$ salidas, c/u exclusivamente destinada para su `Stream` consumidor.

No es necesario generar `Split` para mapeo en outputs, puede usarse cualquier map de la composición aunque sea consumido por otro filtro en la cadena.

## Cadenas de Streams (Sintaxis)

A continuación, la sintaxis de los distintos tipos de `Stream`:

| Tipo | Sintaxis | Split* |
|-|-|-|
| `Multimedia` | `[$index$:v]operacion1=opt1=val1:opt2=val2;operacion2=opt1=val1:opt2=val2[$id$_v];[$index$:a]operacion1=opt1=val1:opt2=val2;operacion2=opt1=val1:opt2=val2[$id$_a]` | `[$id$_v]split=2[$id$salida1_v][$id$salida2_v];[$id$_a]split=2[$id$salida1_a][$id$salida2_a]` |
| `Etapa` y `Segmento` | `[$subject_id$_v]operacion1=opt1=val1:opt2=val2;operacion2=opt1=val1:opt2=val2[$id$_v];[$subject_id$_a]operacion1=opt1=val1:opt2=val2;operacion2=opt1=val1:opt2=val2[$id$_a]` | `[$id$_v]split=2[$id$salida1_v][$id$salida2_v];[$id$_a]split=2[$id$salida1_a][$id$salida2_a]` |
| `Disposal` y `Mask` | `[$contained_stream1_id$_v][$contained_stream2_id$_v]operacion_de_disposal=opt1[$id$_v];[$contained_stream1_id$_a][$contained_stream2_id$_a]operacion_de_merge_de_audio=opt1=val1:opt2=val2[$id$_a]` | `[$id$_v]split=2[$id$salida1_v][$id$salida2_v];[$id$_a]split=2[$id$salida1_a][$id$salida2_a]` |

\* para 2 procedencias de id 'salida1' y 'salida2'.

Recordar que las operaciones son obtenidas del `apply` de cada `Stream`.

Las `Etapa` pueden no especificar un `subject` sólo si están dentro de un `Segmento`, para heredarlo. Por eso, para un `Segmento` se generan al menos $n$ procedencias para $n$ `Etapa` contenidas que no tengan `subject` propio (mas `Split` de otros `Stream` que le requieran).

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






# Montaje de cadena final de FFMPEG

Toma lugar sobre el final de la secuencia del intérprete, cuando todo `Stream` tenga su cadena de composición definida.

Entonces se concatenarán secuencialmente las cadenas de todo `Stream`, separadas por `;`, constituyendo al _filter graph_.

La sintaxis para el montaje de las cadenas de FFMPEG:

`ffmpeg [global] {[input_0_options] -i input_0_path [input_1_options] -i input_1_path} [filter_chain] {[output_0_options] output_0_path}`

<sub>

- `[...]`: opcional
- `{...}`: al menos una vez

[Documentación sobre este proceso y otros en FFMPEG](./Comandos%20Básicos%20FFMPEG.md)

</sub>

Entre `Specs` varían determinados valores de renderizado cuya inclusión como símbolos ($WIDTH$, $HEIGHT$, $COLORSPACE$, etc.) está contemplada dentro del catálogo de operaciones.

Para poder obtener una misma composición con distintos valores de renderizado, se generará a partir de un archivo primordial del filter_graph (`./composicion.txt`, que mantendrá dichos valores como símbolos), versiones `./composicion_{Spec_id}.txt` con los valores sustituidos y correspondientes a cada `Specs`.

Dado lo anterior, habrá $n$ comandos finales para $n$ `Specs` de una composición RCY.

## Global

`[global]`

Bajo `Global` en la sección de `Metadatos`. Serie de argumentos pasados directamente, globales para la ejecución de FFMPEG.

## Inputs 

`{[input_0_options] -i input_0_path [input_1_options] -i input_1_path}`

Será generada con los `path` de archivo en el orden de declaración dentro de RCY (esto se consigue con los `index` de los diferentes `Multimedia`).

A cada input puede anteceder una serie de argumentos directamente parseadas de RCY (así se ingresarán en la cadena final) como argumentos, y se tiene bajo `input_opts` en cada `Stream` de tipo `Multimedia`.

## Filter_chain / composición

`[filter_chain]`

Contenida dentro de un archivo, incluido después de la flag `-filter_complex_script`, consistirá en la concatenación ordenada de todas las cadenas de composición de todo `Stream` de la RCY.

Su grafo, contendrá todo map requerido para las distintas renderizaciones requeridas por los distintos `Specs`.

## Renderizado (mapping + output)

`{[output_0_options] output_0_path}`

### Mapping

Los mappings del grafo del archivo "./composicion_{Spec_id}.txt", serán mapeados a las distintas salidas requeridas por cada `Specs`.

### Output

El número de salidas corresponde al número de `mappings` bajo cada `Specs` bajo `Salidas`*

\* De no haber `Specs`, habrá exactamente una salida con las configuraciones por defecto y con los mappings de audio y video finales de la secuencia total de la RYC; De no haber `mappings` bajo algún `Specs`, se utilizarán los mappings de audio y video finales de la secuencia total de la RYC.

En las llamadas `filter_chains` de FFMPEG se pueden mapear streams siguiendo determinada sintaxis de mapeo que toma como entrada de un nuevo filtro a la salida de un filtro previo.






# Glosario
- Precedencia: Entiéndase el origen de la secuencia A/V de que se trata. *
- Procedencia: Entiéndase destino(s) de la secuencia A/V de que se trata. *
- Orígenes: Entiéndase los paths a todo archivo involucrado en la composición de la que toma precedencia un `Stream`
- A/V: Audio y video.
- RCY: Rutina de contenido de YAML.

<sub>\* Todo `Stream` que requiera reutilizar determinada secuencia A/V ya compuesta por un `Stream` previamente declarado en la RCY, tiene a dicho `Stream` de origen como precedencia y, por ello, el `Stream` que reutiliza la secuencia es procedencia de su precedencia.<br>Hay una excepción importante en el caso de los `Stream` tipo `Multimedia`, pues su precedencia es un archivo, aún así, su secuencia A/V es reutilizable.</sub>

# A futuro

Los nombres de los tipos de `Stream` llegan a ser meramente simbólicos en muchos de los casos, pero eso es por ahora. A futuro, tan solo con la idea de un sistema gestor de rutinas, networks y creadores, será notable la utilidad de estos nombres y de la propiedad declarativa de las RCY (usos a futuro para la trazabilidad y estructuración de análisis de rutinas).

