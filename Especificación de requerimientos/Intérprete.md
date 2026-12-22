# Intérprete de rutinas YAML

# Necesidad

Automatizar el proceso de edición acortaría significativamente esa brecha en términos de tiempo y calidad sólo sí el mecanismo automatizador puede lidiar con composiciones de distinto nivel de complejidad y caos, así como producir resultados naturales, humanos y profesionales.

# Objetivo

Plantear una solución disruptiva para la edición de video automática, que ofrezca resultados de calidad, naturales y profesionales, a la altura del nivel de complejidad requerido para distinas composiciones y flujos de producción.

Key results:
- Generar comandos reproducibles para el 100% de RCY
- Reducir tiempo de edición en un 90%, frente a un software y flujo de edición convencionales
- Generar correctamente una salida por cada Spec, sustituyendo todos los parámetros configurables y sin modificar el grafo base.


# Funcionalidades

1. Validar estructura de rutina RCY
2. Validar multimedia referenciada en rutina RCY
3. Construir comandos para composiciones de distintos tipos de Stream
4. Permitir previsualizar a los distintos componentes de la rutina
5. Exportado de los distintos componentes de la rutina bajo distintas especificaciones de salida


5. Habilitar la carga de catálogos y gestionar su compatibilidad para distintas:
   - operaciones
   - interfaces
   - presets de salida


# Restricciones

1. Uso de librería [YAML-CPP](https://github.com/jbeder/yaml-cpps) para el análisis de archivos YAML
2. Uso de librería [NLOHMANN-JSON](https://github.com/nlohmann/json) para el análisis de archivos JSON
3. `ffplay` para renderizado veloz de previsualización (uso de ultrafast, 20fps, bajo muestreo de audio).
4. Nuevos filtros del catálogo deben referenciar a filtros existentes en FFMPEG.
5. Catálogo JSON de operaciones e interfaces, con campos adecuados para parámetros requeridos por los distintos tipos de operaciones.
6. Interfaz `PyQt5` dinámica, carga una interfaz del catálogo bajo demanda.
7. Elementos de interfaz adecuados al tipo de parámetro requerido, que contemple:
   - Valor por defecto.
   - Tipo de elemento de interfaz (lista desplegable, campo de texto, path, etc).
   - Opcional o requerido.
   - Mutua exclusión con otros parámetros.
8. Bajo todo `apply` sólo se permiten operaciones declaradas en el catálogo.
9. Intérprete RCY, lectores de YAML y de catálogos e interfaz, deben ser módulos independientes.



# Reglas de Negocio

- Ninguna `Etapa` puede contener otros elementos.
- Todo `Mask` o `Disposal` debe contener mínimo dos elementos.
- `Mask` debe tener atributo `mask` obligatorio.
- Las `Specs` deben sobreescribir los presets por defecto.
- Bajo `apply` sólo pueden ingresarse operaciones correspondiente a una entrada en el catálogo de operaciones.
- Toda operación del catálogo de interfaces debe referenciar a un comando FFMPEG.

## Reglas por Tipo de Stream

### Multimedia:

- Su `index` determina el orden en que se incluirá como input en el comando FFMPEG.
- Según su `filetype` (Audio, Imagen, Video) se aplican cadenas de normalización diferentes.
- Todo `Multimedia` se normaliza según las configuraciones de salida (`Specs`).

### Segmento:

- Es contenedor de otros `Stream`.
- Si una `Etapa` no tiene subject, hereda el del `Segmento` contenedor.
- Si una `Etapa` hereda y tampoco tiene `i` y/o `f`, hereda los del `Segmento`.

### Etapa:

- Es la unidad básica de operación.
- No puede contener otros elementos.
- Debe tener `subject` propio (si está dentro de un `Segmento`, puede no tenerlo y en cambio heredarlo).

### Disposal:

- Debe contener mínimo 2 `Stream`.
- Bajo `apply` solo puede haber una operación y debe ser de tipo `Disposal`.
- Puede tener `master_clip` para definir duración.
- Control de audio mediante `keep_audio`.

### Mask:

- Debe contener mínimo 2 `Stream`.
- Bajo apply solo puede haber una operación y debe ser de tipo `Mask`.
- Debe tener atributo `mask` obligatorio, que referencíe a un `Multimedia`.
- Puede tener `master_clip` para definir duración.
- Control de audio mediante `keep_audio`.

## Reglas Generales de Stream

- Todo `Stream` debe tener un `id` alfanumérico único y obligatorio ([Aa-Zz0-9]).
- La precedencia y procedencia se manejan mediante los `id`.
- Se pueden definir rangos con `i` y `f` (inicio y fin):
- Sin `i` ni `f` se operará sobre toda la secuencia.
   - Solo `i`: desde `i` hasta el final.
   - Solo `f`: desde el inicio hasta `f`.
   - Ambos: desde `i` hasta `f`.
- Se pueden definir transiciones `entrance` y `walkout` (usando xfade).
- Si no hay `apply` o está vacío: `apply`="null" (filtro nulo de FFMPEG).

## Reglas de Montaje y Composición

- Se deben generar $n$ `Split` por cada `Stream` que tenga $n$ consumidores, si $n>1$ (`Stream` de un solo consumidor no requiere).
- Las cadenas de cada `Stream` se concatenan secuencialmente con `;` para formar el filter_complex.
- Los `Specs` generan una versión distinta del archivo `./composicion_{id}.txt` con los valores sustituidos.
- Los metadatos se escriben al final en cada contenedor de salida (mkv o mp4).
- Todos los recursos `Multimedia` pasan por una cadena de normalización antes de usarse.


# Flujo general

En general este es el flujo del intérprete:

1. Cargar el archivo YAML y el catálogo de operaciones; Validar RCY, unicidad de índices, existencia de archivos
2. Cargar los presets de salida y sustituir los valores por defecto requeridos.
3. Cargar Recursos y sus `Multimedia`. 
4. Monta cadena de normalización de todo `Multimedia`.
5. Cargar Rutina y sus `Stream`.
6. Monta cadena de todo `Stream`.
7. Montar cadenas: $n$ cadenas finales para $n$ `Specs`.


# Arquitectura

- Módulo de carga y parseo de RCY:
   1. Valida RCY, unicidad de índices, existencia de archivos
   2. Instancia todos los `Spec`, dentro de una cola.
   3. Instancia los distintos tipos de `Stream` manteniendo el orden de la secuencia, dentro de una cola

- Módulo de montaje de cadenas:

   -- EN ESTE PUNTO INICIO ITERACIÓN DE STREAMS (ITERANDO DENTRO DE ITERACIÓN)

      -- EN ESTE PUNTO INICIA ITERACIÓN DE SPECS

      1. Se crea dentro del arreglo `PRESETS` una copia `RENDER_SETTINGS` del preset default de configuraciones de salida
      2. Toma el próximo `Spec` y sobreescribe las configuraciones correspondientes en `RENDER_SETTINGS`

      -- EN ESTE PUNTO FINALIZA ITERACIÓN DE SPECS
   
   3. Toma el próximo `Stream` acorde al orden de la secuencia de RCY y envía al módulo intermediario:
      - El `Stream` (contiene sus orígenes, precedencia, operaciones)
      - `PRESETS`
   
   -- EN ESTE PUNTO FINALIZA ITERACIÓN DE STREAMS
   
   4. Crea string `filter_graph`: Conecta todas las cadenas siguiendo secuencia de RCY.
   5. Se guarda `filter_graphh` como `./composicion.txt`
   6. Envía `filter_graph` al Módulo de sustitución de símbolos

- Módulo intermediario Montaje-Previsualización:
   1. Convierte a JSON:
      - `PRESETS`
      - `Stream`
   2. Calcula cadena de ffmpeg_inputs:
      A partir de los origin paths de `Stream`, tal que "-i {origin_path_1} ... -i {oirigin_path_n}"
   2. Envía al módulo de previsualización:
      - JSON PRESETS
      - JSON `Stream`
      - Cadena global = "ffmpeg"
      - Cadena ffmpeg_inputs
      - Cadena de precedencia = obtener con `Stream.getPrecedence()`
      - Arreglo de `apply`
      - Cadena de previsualización = "-c:v libx264 -preset ultrafast -tune zerolatency -crf 28 -r 20 -c:a aac -ar 22050 -ac 1 -b:a 64k -f mpegts - | ffplay -fflags nobuffer -flags low_delay -framedrop -sync ext -"
   3. La respuesta constituye la `chain` de dicho `Stream`

- Módulo de previsualización: 

   -- EN ESTE PUNTO COMIENZA ITERACIÓN DE OPERACIONES

   1. Toma la próxima operación del `apply` del `Stream` y consulta su interfaz correspondiente en el catálogo de operaciones.
   2. Captura la información ingresada en la interfaz y la añade a la `chain`
      -- EN ESTE PUNTO INICIA ITERACIÓN DE PRESETS
      3. Sustituye todo símbolo con su valor correspondiente de `RENDER_SETTINGS` en la `chain`
      4. Concatena global + ffmpeg_inputs + cadena de precedencia + `chain` + mappings (`id`+"a", `id`+"b") + cadena de previsualización.
      5. Muestra renderización veloz con `ffplay`
      -- EN ESTE PUNTO FINALIZA ITERACIÓN DE PRESETS

   -- EN ESTE PUNTO FINALIZA ITERACIÓN DE OPERACIONES

   6. Retorna valor (SIN LOS SÍMBOLOS SUSTITUIDOS) de la `chain`

- Módulo de sustitución de símbolos en _filter graph_ base:

   -- EN ESTE PUNTO INICIA ITERACIÓN DE PRESETS

   1. Crea una copia de `filter_graph`, `filter_graph_copy` y `cnt`=0
   2. Toma el próximo PRESET y sustituye todo símbolo dentro de `filter_graph_copy` por su valor correspondiente.
   3. Guarda `filter_graph_copy` como `./composicion_{cnt}.txt` y `cnt`+=1

   -- EN ESTE PUNTO FINALIZA ITERACIÓN DE PRESETS

![Diagrama de despliegue](./Diagrama%20de%20despliegue.png)


# Glosario

- Precedencia: Entiéndase el origen de la secuencia A/V de que se trata \*.
- Procedencia: Entiéndase destino(s) de la secuencia A/V de que se trata \*.
- Orígenes: Entiéndase los paths a todo archivo involucrado en la composición de la que toma precedencia un `Stream`.
- A/V: Audio y video.
- RCY: Rutina de contenido de YAML, por su naturaleza declarativa, compactitud y mejor experiencia al escribir una rutina
- STD: Subtitle Timestamp Driven
- PSD: Predefined Structure Driven

\* Todo `Stream` que requiera reutilizar determinada secuencia A/V ya compuesta por un `Stream` previamente declarado en la RCY, tiene a dicho `Stream` de origen como precedencia y, por ello, el `Stream` que reutiliza la secuencia es procedencia de su precedencia.

Hay una excepción importante en el caso de los `Stream` tipo `Multimedia`, pues su precedencia es un archivo, aún así, su secuencia A/V es reutilizable.

# Preguntas
- ¿Convendría plantear una gramática para el análisis de RCY?
- ¿Podría conseguirse un intérprete similar pero que analice símbolos en subtítulos?
- En qué se parece RCY a una EDL (Edit Decision List)

# A futuro: Líneas de desarrollo
- Implementar un sistema de edición por símbolos en subtítulos (Ver Notas)
- Uso de vectores `svg` para:
   - Trazar movimiento de elementos (imágenes, video, subtítulos).
   - Masking de elementos (contorno para máscaras)
- Implementación de audio 8D
- Compilar nuevos filtros y shaders a FFMPEG
- Implementar computer vision

# Notas
El intérprete es muy restrictivo con videos caóticos. Sólo te permite ajustar el inicio-fin de segmentos predefinidos, y si quieres automatizar edición, te plantea una disyuntiva en el diseño de RCY:
   1. Diseño específico (restringe grabación a apegarse a la segmentación).
   2. Diseño abstracto (permisivo con grabación/contenido, pero la edición no comunica nada).

En cambio, el lenguaje natural comunica libremente gracias a la semántica, y eso da cabida a muchas salidas de edición apegadas al lenguaje. Como complemento a las RCY, debería haber un sistema de edición por subtítulos.

Los subtítulos son una secuencia de texto apegadas a rangos de tiempo, que denotan un mensaje (contenedor de semántica, conformado por distintas estructuras léxicas y sintácticas, con estructuras compuestas como lexemas, oraciones, párrafos).

Este sistema debe facilitar la edición semántica, consciente de:
   - sentimientos
   - estructura de subtítulos
   - contexto

Si las RCY discretizaban la edición de video en Streams, este sistema discretiza la edición de video en RCY asignadas a las timestamps de distintos tipos de estructuras.

