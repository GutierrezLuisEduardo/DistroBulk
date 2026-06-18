# Intérprete de rutinas YAML - DistroBulk

`Última modificación: 17/06/2026`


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

## Reglas de Catálogos e Interfaz

- El catálogo JSON define operaciones e interfaces.
- Solo se permiten operaciones declaradas en el catálogo.
- La interfaz PyQt5 es dinámica y carga elementos según el catálogo.
- Los elementos de interfaz deben respetar:
   - Valor por defecto.
   - Tipo de parámetro (lista, texto, path, etc.).
   - Obligatorio / opcional.
   - Mutua exclusión con otros parámetros.

## Otras Reglas Implícitas / Técnicas

- Uso obligatorio de <yaml-cpp/yaml.h> para YAML.
- ffplay para previsualizaciones (ultrafast, bajo fps, bajo muestreo de audio).
- Los nuevos filtros deben ser combinaciones de filtros existentes de FFMPEG.
- Los módulos (intérprete RCY, lectores YAML/JSON, catálogo, interfaz) deben ser independientes.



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



# Glosario

- Precedencia: Entiéndase el origen de la secuencia A/V de que se trata \*.
- Procedencia: Entiéndase destino(s) de la secuencia A/V de que se trata \*.
- Orígenes: Entiéndase los paths a todo archivo involucrado en la composición de la que toma precedencia un `Stream`.
- A/V: Audio y video.
- RCY: Rutina de contenido de YAML, por su naturaleza declarativa, compactitud y mejor experiencia al escribir una rutina

\* Todo `Stream` que requiera reutilizar determinada secuencia A/V ya compuesta por un `Stream` previamente declarado en la RCY, tiene a dicho `Stream` de origen como precedencia y, por ello, el `Stream` que reutiliza la secuencia es procedencia de su precedencia.

Hay una excepción importante en el caso de los `Stream` tipo `Multimedia`, pues su precedencia es un archivo, aún así, su secuencia A/V es reutilizable.