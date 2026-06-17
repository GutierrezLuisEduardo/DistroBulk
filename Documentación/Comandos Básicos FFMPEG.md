# Operando con Videos
## Operaciones con videos h.264/aac de contenedor mp4/mkv
### Normalizado de videos:
> Bajo la etiqueta `Salidas` se encuentran todos los `Specs` contenedores de las especifiaciones normalización de cada salida.

> Contenedores a usar: mp4 y mkv.

### Comando de normalización
```distrobulk
ffmpeg -i ARCHIVO_INPUT -filter_complex \
"[0:v]fps=30,setpts=PTS-STARTPTS,scale=w=1920:h=1080:force_original_aspect_ratio=decrease,\
pad=1920:1080:(ow-iw)/2:(oh-ih)/2,colorspace=all=bt709[v];\
[0:a]aresample=96000,asetrate=96000,asetpts=PTS-STARTPTS,loudnorm=I=-14:LRA=7:TP=-2[a]" \
-map "[v]" -map "[a]" -r 30 -ac 2 -c:v libx264 -c:a aac -b:a 400k ARCHIVO_SALIDA
```
<details><summary> Detalles del comando &leftarrow;</summary> 

- aresample: Remuestrea el audio (ctdad. de muestras/segundo).
- asetrate: Fija la tasa declarada (en los metadatos, no modifica datos pero sí el ritmo al que se leen).
- El bitrate del audio (-b:a) es la calidad (320kbps)
- El muestreo es cuántas (aresample) veces por segundo se captura la señal del audio. (96Hz)
  - Juntos, `aresample` (muestreo efectivo) y `asetrate` (muestreo inscrito en metadatos, "ritmo") pueden variar la velocidad/el tono sin alterar el tono/la velocidad.
- El códec (-c:a) es el formato en que se almacena. (aac)
- FLAG NO CONSIDERADA PARA SU IMPLEMENTACIÓN `-ar`: Como `asetrate`, fija una tasa de muestreo a nivel de metadatos solamente.
</details>

El comando anterior ya normaliza:
- Audio bicanal
- Reseteo de PTS
- Códecs de audio y video
- FPS y de muestreo de audio
- Video 30 fps CFR.(No se requiere CBR)
- Dimensiones
- Formato de color (bt709)
- Formato de pixel (yuv420p)
- Generar audio silencioso en videos s/audio.
- Audio normalizado a -14 LUFs

## Colorimetría
La primera cadena de filtros complejos estará dedicada a la colorimetría y normalización de los videos involucrados en la rutina. La colorimetría debe llevarse en este orden: balance de blancos, corrección de color, aplicado de LUT, aplicado de grading.

# Implementaciones del intérprete
C/archivo involucrado en la rutina de contenido está denotado por una `Multimedia`. Dentro, se especifican `path` y `type` de archivo, así como las operaciones `apply` de colorimetría.
  
```html
<Multimedia id="" apply="" type="" path="">
```

# Filtros a Implementar
> Revisar la compatibilidad/casos de uso de c/comando previo a implementarlo. Preferir siempre la versión CUDA (si la hay), para aceleración por hardware.

> VC: versión CUDA, CC: Compatible con Comandos, RE: Requiere entradas de múltiple testeo

Valores de planos
| Bit | Valor | Plano                   |
| --- | ----- | ----------------------- |
| 0   | 1     | Y (luma)                |
| 1   | 2     | U (chroma azul)         |
| 2   | 4     | V (chroma rojo)         |
| 3   | 8     | A (alfa, transparencia) |

Para comandos con la opción `planes`:
- 15: → 1+2+4+8 - todos los planos (YUV + alfa).
- 1: → solo Y (luminancia).
- 3: → Y y U (1 + 2).
- 7: → Y, U, V (sin alfa).
- 8: → solo A (alfa).
- 0: → no aplica ningún filtro (no tiene efecto).

<details><summary>Filtros de Video</summary>

## Corrección de color básica
[eq](https://ffmpeg.org/ffmpeg-filters.html#eq): Ajuste de brillo, contraste, saturación y gamma. RE

[exposure](https://ffmpeg.org/ffmpeg-filters.html#exposure): Aclarar u oscurecer. RE

[hue](https://ffmpeg.org/ffmpeg-filters.html#hue): Cambia matiz y saturación de la imagen. RE

[selectivecolor](https://ffmpeg.org/ffmpeg-filters.html#selectivecolor): Ajusta colores específicos sin afectar otros. RE

[colortemperature](https://ffmpeg.org/ffmpeg-filters.html#colortemperature): Ajusta la temperatura del color para hacer la imagen más cálida o fría. RE

[lut3d](https://ffmpeg.org/ffmpeg-filters.html#lut3d): Aplica tablas de búsqueda para modificar colores, tonos y luminancias.RE

[colorspace](https://ffmpeg.org/ffmpeg-filters.html#colorspace): Cambia el espacio de color de la imagen (útil para implementar el formato de pixel bt.709, estándar en la industria). VC

[tmix](https://ffmpeg.org/ffmpeg-filters.html#tmix) y [blend](https://ffmpeg.org/ffmpeg-filters.html#blend): Efectos de fusión de frames

[colorchannelmixer](https://ffmpeg.org/ffmpeg-filters.html#colorchannelmixer): Mezcla los canales de color para crear efectos o correcciones personalizadas.

[geq](https://ffmpeg.org/ffmpeg-filters.html#geq): Aplica una expresión a cada pixel.

[vignette](https://ffmpeg.org/ffmpeg-filters.html#vignette): Añade un viñeteado oscuro o claro alrededor de los bordes.

[colorize](https://ffmpeg.org/ffmpeg-filters.html#colorize): dado un color, tinta uniformemente el video.

[colorhold](https://ffmpeg.org/ffmpeg-filters.html#colorhold): desatura todos los colores excepto por un rango de color.

[vibrance](https://ffmpeg.org/ffmpeg-filters.html#vibrance): Aumenta la saturación de colores menos saturados para dar más vida a la imagen.

[monochrome](https://ffmpeg.org/ffmpeg-filters.html#monochrome): Convertir video a escala de grises.

[negate](https://ffmpeg.org/ffmpeg-filters.html#negate): Invertir colores del video

##  Máscaras 
```html
<!-- Las máscaras pueden ser conducidas por SVG/imagen/video -->
<Mask id="" mask="" apply="">[Etapa(s)/Mask(s)/Disposal(s)]</Mask>
```
[maskedmerge](https://ffmpeg.org/ffmpeg-filters.html#maskedmerge): Fusiona las dos escenas según la máscara: donde la máscara es negra se ve la primera escena, donde es blanca la segunda, y en los valores intermedios ambas se mezclan suavemente. Ideal para transiciones creativas.

[maskfun](https://ffmpeg.org/ffmpeg-filters.html#maskfun): Aplican efectos de color limitados a regiones específicas mediante máscaras.

[chromakey](https://ffmpeg.org/ffmpeg-filters.html#chromakey): . VC.

##  Desenfoque y enfoque 
[avgblur](https://ffmpeg.org/ffmpeg-filters.html#avgblur): Aplica un desenfoque general a la imagen.

[boxblur](https://ffmpeg.org/ffmpeg-filters.html#boxblur): Desenfoque usando un filtro de caja para suavizar la imagen.

[avgblur](https://ffmpeg.org/ffmpeg-filters.html#avgblur): Desenfoque promedio para suavizar.

[bilateral](https://ffmpeg.org/ffmpeg-filters.html#bilateral): Desenfoque que preserva bordes para suavizar sin perder detalles. VC.

[dblur](https://ffmpeg.org/ffmpeg-filters.html#dblur): Desenfoque direccional.

[gblur](https://ffmpeg.org/ffmpeg-filters.html#gblur): Desenfoque gaussiano para suavizar.

[smartblur](https://ffmpeg.org/ffmpeg-filters.html#smartblur): Desenfoque inteligente que preserva detalles.

[unsharp](https://ffmpeg.org/ffmpeg-filters.html#unsharp): Enfoca la imagen resaltando bordes.

[varblur](https://ffmpeg.org/ffmpeg-filters.html#varblur): Desenfoque variable según la región de un vector: superuser.com/questions/901099/ffmpeg-apply-blur-over-face

##  Denoising 

- [nlmeans](https://ffmpeg.org/ffmpeg-filters.html#nlmeans): para calidad exigente
  
- [atadenoise](https://ffmpeg.org/ffmpeg-filters.html#atadenoise) + [hqn3d](https://ffmpeg.org/ffmpeg-filters.html#hqn3d) + [unsharp](https://ffmpeg.org/ffmpeg-filters.html#unsharp) para resultados aceptables.

##  Recorte y escalado 
[crop](https://ffmpeg.org/ffmpeg-filters.html#crop): Recorta una región específica de la imagen.

[cropdetect](https://ffmpeg.org/ffmpeg-filters.html#cropdetect): Detecta automáticamente áreas negras para recorte.

[scale](https://ffmpeg.org/ffmpeg-filters.html#scale): Cambia el tamaño de la imagen. VC.

[pad](https://ffmpeg.org/ffmpeg-filters.html#pad): Añade bordes para ampliar el tamaño del video.

##  Rotación y volteo 
[rotate](https://ffmpeg.org/ffmpeg-filters.html#rotate): Rota la imagen un ángulo especificado.

[transpose](https://ffmpeg.org/ffmpeg-filters.html#transpose): Rota y voltea la imagen (por ejemplo, rotar 90 grados y voltear).

##  Superposición y disposición espacial de videos/imágenes 
```html
<Disposal id="" apply=""> [Etapa(s)/Mask(s)/Disposal(s)] </Disposal>
```
[overlay](https://ffmpeg.org/ffmpeg-filters.html#overlay): Superpone una imagen o video. VC.

[xstack](https://ffmpeg.org/ffmpeg-filters.html#xstack): Agrupar videos en una interfaz personalizada.

##  Segmentación
```html
<Etapa id="" apply="" subject="" i="" f=""> </Etapa>
```
[trim](https://ffmpeg.org/ffmpeg-filters.html#trim): Obtener un subclip del video con rangos timebase (PTS) o timestamps.
</details>

<br>

<details><summary>Filtros de Audio</summary>

## Corrección, normalización y manejo básico de audio 
[atrim](https://ffmpeg.org/ffmpeg-filters.html#atrim): Obtener un subclip del audio con rangos timebase (PTS) o timestamps.

[afade](https://ffmpeg.org/ffmpeg-filters.html#afade): Aplica fundidos de entrada o salida en el audio.

[aformat](https://ffmpeg.org/ffmpeg-filters.html#aformat): Cambia el formato del audio (canales, sample format).

[aresample](https://ffmpeg.org/ffmpeg-filters.html#aresample): Cambiar la frecuencia de muestreo y ajustar el audio para que coincida con las marcas de tiempo.

[asetrate](https://ffmpeg.org/ffmpeg-filters.html#asetrate): Cambia la tasa de muestreo sin alterar la duración. (hacer más/menos rápido y más/menos agudo un audio)

[atempo](https://ffmpeg.org/ffmpeg-filters.html#atempo): Cambia la velocidad (tempo) del audio sin alterar el tono.

- atempo  + asetrate: ffplay video.mp4 -af "asetrate=[RATE_ORIGINAL_DE_AUDIO]*2, atempo=0.5" mantiene el tempo, manipula el tono

[loudnorm](https://ffmpeg.org/ffmpeg-filters.html#loudnorm): Normalización de audio alineada al estándar de la industria.

[volume](https://ffmpeg.org/ffmpeg-filters.html#volume): Ajusta el volumen del audio.

[acontrast](https://ffmpeg.org/ffmpeg-filters.html#acontrast): Ajusta el contraste dinámico del audio.

[adynamicequalizer](https://ffmpeg.org/ffmpeg-filters.html#adynamicequalizer): Apply dynamic equalization to input audio stream.

[adynamicsmooth](https://ffmpeg.org/ffmpeg-filters.html#adynamicsmooth): Suaviza cambios bruscos en el audio.

[aeval](https://ffmpeg.org/ffmpeg-filters.html#aeval): Modifica una señal de audio existente evaluando expresiones matemáticas para cada muestra de cada canal.

[aexciter](https://ffmpeg.org/ffmpeg-filters.html#aexciter): Añade armónicos para enriquecer el sonido.

[aecho](https://ffmpeg.org/ffmpeg-filters.html#aecho): Añade eco al audio.
</details>

<br>

<details><summary>Filtros por Investigar</summary>

## Filtros por Investigar
[thumbnail](https://ffmpeg.org/ffmpeg-filters.html#thumbnail): 

[backgroundkey](https://ffmpeg.org/ffmpeg-filters.html#backgroundkey): 

[blackdetect](https://ffmpeg.org/ffmpeg-filters.html#blackdetect): 

[blockdetect](https://ffmpeg.org/ffmpeg-filters.html#blockdetect): 

[blurdetect](https://ffmpeg.org/ffmpeg-filters.html#blurdetect): 

[convolution](https://ffmpeg.org/ffmpeg-filters.html#convolution): 

[cropdetect](https://ffmpeg.org/ffmpeg-filters.html#cropdetect): 

[deband](https://ffmpeg.org/ffmpeg-filters.html#deband): 

[deblock](https://ffmpeg.org/ffmpeg-filters.html#deblock): 

[delogo](https://ffmpeg.org/ffmpeg-filters.html#delogo): 

[deshake](https://ffmpeg.org/ffmpeg-filters.html#deshake): 

[dnn_classify](https://ffmpeg.org/ffmpeg-filters.html#dnn_classify): 

[dnn_detect](https://ffmpeg.org/ffmpeg-filters.html#dnn_detect): 

[curves](https://ffmpeg.org/ffmpeg-filters.html#curves): 

[edgedetect](https://ffmpeg.org/ffmpeg-filters.html#edgedetect): 

[erosion](https://ffmpeg.org/ffmpeg-filters.html#erosion): 

[framepack](https://ffmpeg.org/ffmpeg-filters.html#framepack): 

[framestep](https://ffmpeg.org/ffmpeg-filters.html#framestep): 

[freezedetect](https://ffmpeg.org/ffmpeg-filters.html#freezedetect): 

[greyedge](https://ffmpeg.org/ffmpeg-filters.html#greyedge): 

[hsvkey](https://ffmpeg.org/ffmpeg-filters.html#hsvkey): 

[lenscorrection](https://ffmpeg.org/ffmpeg-filters.html#lenscorrection): 

[lensfun](https://ffmpeg.org/ffmpeg-filters.html#lensfun): 

[lumakey](https://ffmpeg.org/ffmpeg-filters.html#lumakey): 

[frei0r](https://ffmpeg.org/ffmpeg-filters.html#frei0r): 

[haldclut](https://ffmpeg.org/ffmpeg-filters.html#haldclut): 

[hwupload_cuda](https://ffmpeg.org/ffmpeg-filters.html#hwupload_cuda): 

[inflate](https://ffmpeg.org/ffmpeg-filters.html#inflate): 

[setts](https://ffmpeg.org/ffmpeg-filters.html#setts): INVESTIGAR, IMPORTANTE
</details>

# Flujo de Trabajo FFMPEG
## Inputs
Pueden venir de la red, un directorio local, y pipes usando cat.
ffmpeg - i:
    - https://www.videos.com/videos/video.mp4
    - /user/media/video.mp4
    - cat video.mp4 | ffmpeg -i - -f wav pipe:1 (add ' | pv ' before the output to see the progress) > output.wav
    - micrófono y otros periféricos

`cat` permite concatenar comandos, combinar operaciones, añadir transformaciones al input, leer fuentes no estándar de streams en vivo, y evitar problemas de buffering especialmente con archivos grandes. Puede ser muy útil si quieres construir una pipeline de diferentes programas o spare reading and writing to a local file, pero nota que esta técnica tiene limitaciones (POR INVESTIGAR).

## Outputs
Deben tener un formato y contenedor (el manejo automático de estos por parte de FFMPEG puede acarrear problemas).

Puede exportarse mediante varios protocolos (archivo local, FTP, message queue, streaming). Un output debe tener un formato y un contenedor.

## Streams
Un solo input puede contener múltiples streams, accesibles para FFMPEG a través de un índice numérico (basado en 0).

`[0:0]: input 0, stream 0; [0:1] input 0, stream 1`

Alternativamente, 

`[0:v]: input 0, stream de video; [0:a] input 0, stream de audio`

## Mapping
Los labels:
- deben declararse*
- pueden asignarse a `n` outputs
- no usarlos despues de declararlos generará un error
- pueden asignarse una sola vez
- pueden crearse `n` copias de un stream a través del filtro `split`
b
\* Únicamente los labels de índice numérico `[input:stream]` pueden ser accesibles sin previa declaración, pero su disponibilidad se limita al número de inputs y, en particular, del número de streams de c/input.

## Filtering
> Modificación de frames decodificados.

Las composiciones complejas sólo pueden conseguirse a través de `-filter_complex`/`-filter_complex_script`, pues además de hacer todo lo que `-vf`, permite interconectar operaciones o disponerlas, todo a través de labels, para su posterior asignación a cualquier ctdad. de outputs.

## CLI Syntax
FFMPEG tiene una sintaxis simple, aunque no necesariamente intuitiva para novatos:

ffmpeg [global_options] {[input_file_options] -i input_url} ... {[output_file_options] output_url} ...

<sub>

- `[...]`: opcional
- `{...}`: al menos una vez
</sub>

<details markdown='1'><summary>Detalles de las opciones</summary>

**global_options**
Afectan el runtime del programa:
- -y: siempre sobreescribir
- -n: nunca sobreescribir
- -hide_banner: Ocultar banner del programa
- -loglevel: Nivel de registro
- -report: generar un reporte
- -max_alloc: tamaño máximo de un solo bloque de allocation
- -stats: mostrar progreso durante el encoding
- -max_error_rate: ratio of errors (0.0: no errors, 1.0: 100% error maximum error rate)
- -bits_per_raw_sample: number set the number of bits per raw sample
- -vol: volume change audio volume (256=normal)
- -cpuflags: flags force specific cpu flags
- -benchmark: add timings for benchmarking
- -benchmark_all: add timings for each task
- -progress: url write program-readable progress information
- -stdin: enable or disable interaction on standard input
- -timelimit: limit set max runtime in seconds
- -dump: dump each input packet
- -hex: when dumping packets, also dump the payload
- -vsync: video sync method
- -async: audio sync method
- -adrift_threshold: threshold audio drift threshold
- -copyts: copiar timestamps
- -copytb: al copiar streams, copiar también la base de tiempo
- -dts_delta_threshold: threshold timestamp discontinuity delta threshold
- -dts_error_threshold: threshold timestamp error delta threshold
- -xerror: error exit on error
- -filter_complex: create a complex filtergraph
- -lavfi: misma función que `-filter_complex`
- -filter_complex_script: `-filter_complex` pero leyendo la cadena de un archivo.
- -debug_ts: Información de debugging de timestamps
- -g 1: establece GOP (groupOfPictures) en 1, lo que significa que cada cuadro del video será `I`, máxima calidad de imagen pero un archivo más pesado.
- -vdt: n discard threshold
- -psnr: calcular PSNR de frames comprimidos
- -vstats: guardar estadísticas de codificado en un archivo
- -vstats_file: ruta de archivo de guardado para `vstats`
- -qphist: mostrar histograma QP
- -channel: 
- -standard:
- -override_ffserver: sobreescribe opciones de `ffserver`

**input_file_options**
Se pueden especificar antes de cada input:

- +genpts: Tomar (de haberlos) DTS como PTS
- +igndts: Ignorar DTS si existen PTS
- +ignidx: Ignorar el keyframe index del stream.
- -vsync: elimina/duplica frames tal que se alcance una tasa FPS dada.
- -use_wallclock_as_timestamps 1: Asigna la hora del sistema como su PTS durante decodificación.
- -copyts: Contrario al comportamiento default, mantener timestamps intactos, aún si hay desplazamiento inicial, desbordamiento (rollover) o un gran intervalo. Útil para examinar/ajustar timestamps manualmente en conjunto con el filtro `setpts` o el filtro de bitstream `setts`.
</details>
<br>

## Conversiones entre formatos
_CONSIDERAR COMPATIBILIDAD DE CODECS CON C/FORMATO_
- Simple (recodifica si el contenedor de salida es incompatible con el códec original): `ffmpeg -i video.mp4 video.avi`
- Recodificación forzada (recodifica incluso si el codec solicitado es igual): `ffmpeg -i video.mp4 -c:v h264 -c:a aac video.mkv`
- Conservar códec: `ffmpeg -i video.mp4 -c:v copy -c:a copy video.mkv`
- Simple manipulando la tasa de bits de los streams de audio y video: `ffmpeg -i input.mp4 -crf 23 -b:a 192k output.mp4`

> Controla la tasa de bits en h264 y aac respectivamente (útil si se trabaja con mp4 y mkv):
    `-crf 23`: Un valor más bajo significa mejor calidad pero un archivo más pesado; un valor más alto significa menor calidad pero un archivo menos pesado.

## Importante saber
- Cualquier filtro de audio/video  `-vf`, `-filter:v` / `-af`, `-filter:a`, puede conseguirse con `-filter_complex`
- Puede realizarse una concatenación con `concat` o con transiciones `xfade` (permite expresiones personalizadas). En cualquier caso es necesario normalizar todos los videos a juntar. `xfade` viene incluido sólo a partir de la versión 5.1.2.

<details><summary>No relacionados con el proyecto</summary>

Estos comandos podrían ser útiles en algún momento:
### Información del archivo
`ffmpeg -i video.mp4 -hide_banner`
### Quitar el parpadeo de unvideo 
- Con compresión x264:
```bash
ffmpeg -fflags +genpts -i YOUR_FILE -fflags +genpts -i YOUR_FILE -filter_complex "[0:v]setpts=PTS-STARTPTS[top]; [1:v]setpts=PTS-STARTPTS+.033/TB, format=yuva420p, colorchannelmixer=aa=0.5[bottom]; [top][bottom]overlay=shortest=1" -c:v libx264 -crf 26 -an NOFLICKER.mp4
```
- Calidad lossless:
```bash
ffmpeg -fflags +genpts -i YOUR_FILE -fflags +genpts -i YOUR_FILE -filter_complex "[0:v]setpts=PTS-STARTPTS[top]; [1:v]setpts=PTS-STARTPTS+.033/TB, format=yuva420p, colorchannelmixer=aa=0.5[bottom]; [top][bottom]overlay=shortest=1" -c:v libx264 -crf 4 -qp 0 -an losslessNOFLICKER.mp4
```
### Obtener tasas de cuadros de videoss
Listar la información de los archivos de video dentro de un directorio.
```bash
for file in *; do FPS=$(ffprobe -v error -select_streams v:0 -show_entries stream=avg_frame_rate -of default=noprint_wrappers=1:nokey=1 "${file}"); FRAME_DURATION=$(echo "scale=10; 1 / ($FPS)" | bc); echo "$FPS $FRAME_DURATION $file"; done
```

Output :
```
# Frame rate | Duration of a frame | File name
120000/1001 .0083416666 C0999.MP4
120000/1001 .0083416666 C0999.MP4-noflicker.mp4
120000/1001 .0083416666 C1001.MP4
120000/1001 .0083416666 C1001.MP4-noflicker.mp4
120000/1001 .0083416666 C1008.MP4
```
</details>

## Reproducción e información de archivos
- Reproducir un archivo: `ffplay`
- Información de un archivo: `ffprobe -loglevel 0 -print_format json -show_streams video.mp4`, `ffmpeg -i video.mp4 -hide_banner`
> `ffprobe` proporciona un formato de salida más estructurado y detallado para extracción de información específica.

# Por Investigar, Implementar y Recordatorios
POR INVESTIGAR (MUY ÚTIL): filtro 'split'; uso de '?' después de mapeo