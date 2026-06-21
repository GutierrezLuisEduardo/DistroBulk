# Correcciones aplicadas — DistroBulk (Intérprete C++)

## 1. Orden de ejecución Montaje → Previsualización (el más importante)

**Problema:** `main.cpp` llamaba `ChainBuilder::build()` completo (que ya
escribía `composicion.txt`/`composicion_{spec.id}.txt` y construía
`finalCommands` con la cadena "cruda") y **después** recorría los Streams
llamando `PreviewBridge::processStream()`. Los archivos y comandos finales
nunca reflejaban los parámetros elegidos interactivamente en la GUI.

**Solución:**
- `ChainBuilder::build()` ahora acepta un `StreamReadyCallback`
  (`std::function<void(Stream*)>`) que se invoca **por cada Stream**,
  inmediatamente después de construir su `chain` (y aplicar
  entrance/walkout) y **antes** de `appendSplits()` /
  `assembleFilterGraph()` / `writeFiles()` / `buildFinalCommands()`.
- `main.cpp` pasa ahí mismo un lambda que llama
  `PreviewBridge::processStream(s)`, exactamente como especifica la
  arquitectura documentada (pasos 3→4→5→6 de "Módulo de montaje de
  cadenas": el envío al módulo intermediario ocurre **dentro** de la
  iteración de Streams, antes de ensamblar el `filter_graph`).
- Archivos tocados: `ChainBuilder.h`, `ChainBuilder.cpp`, `main.cpp`.

## 2. Bug en `buildDisposalChain` (y mismo defecto en `buildMaskChain`)

**Problema:** `(disp->master_clip ? "first" : "first")` siempre evaluaba a
`"first"`; `master_clip` se parseaba y resolvía como puntero pero nunca
afectaba el resultado. Mismo defecto (ausencia total de uso de
`master_clip`) existía también en `buildMaskChain`, que ni siquiera tenía
la ternaria rota — simplemente nunca lo consultaba.

**Solución:** dado que `amix` sólo admite
`duration=longest|shortest|first`, la regla de negocio ("el Disposal/Mask
tendrá la duración del `master_clip`, o la del primer Stream si no se
especifica") se honra reordenando `audioSrcs` para que la pista
correspondiente a `master_clip` (si existe) quede primera, y manteniendo
`duration=first`. Aplicado simétricamente en `buildDisposalChain` y
`buildMaskChain`.
- Archivo tocado: `ChainBuilder.cpp`.

## 3. `Metadatos` no implementado

**Problema:** no existía clase, campo ni parseo de `Metadatos`; el nodo
YAML se ignoraba silenciosamente y `buildFinalCommands()` no añadía
ningún flag `-metadata`.

**Solución:**
- `VideoProject` gana dos campos: `metadatosGlobal` (string, sección
  `Global` → argumentos `[global]` de FFMPEG) y `metadatosFields`
  (mapa clave→valor con el resto de entradas: `Titulo`, `Autor`,
  `FechaCreacion`, `Descripcion`, etc.).
- `Loader::parseMetadatos()` (nuevo paso 3b, llamado desde `load()`)
  parsea el nodo `Metadatos` (opcional) separando `Global` del resto.
- `ChainBuilder::buildFinalCommands()` antepone `globalArgs` justo después
  de `"ffmpeg "` y añade `-metadata clave="valor"` por cada entrada de
  `metadatosFields`, en **cada** comando de salida (uno por Spec), tal
  como exige la doc: *"Al final del montaje, se escriben los metadatos
  dentro del contenedor de c/salida"*.
- Archivos tocados: `VideoProject.h`, `Loader.h`, `Loader.cpp`,
  `ChainBuilder.cpp`.

## 4. `entrance`/`walkout` (xfade) e `input_opts` por Multimedia

### `input_opts`
**Problema:** no era un campo de `Multimedia`.

**Solución:** se añade `std::string input_opts` a `Multimedia` (parseado
en `Multimedia::parse()`) y se antepone a cada `-i path` correspondiente
en `ChainBuilder::buildFinalCommands()`.
- Archivos tocados: `Stream.h`, `Stream.cpp`, `ChainBuilder.cpp`.

### `entrance` / `walkout`
**Problema:** se parseaban, guardaban y serializaban a JSON para Python,
pero ningún módulo (ni `ChainBuilder` ni `preview_module.py`) generaba
realmente una cadena `xfade`.

**Solución:** nuevo método `ChainBuilder::applyTransitions(Stream* s)`,
invocado justo después de `buildStreamChain(s)` (antes del callback de
previsualización, para que la GUI también vea el resultado en
`chain_base`). Formato esperado: `"<transition>[:<duration>]"` (p.ej.
`"fade"` o `"wipeleft:0.75"`; duración en segundos, default `1.0`).

- **entrance:** genera una fuente sintética negra/silenciosa
  (`color=...` / `aevalsrc=0:...`) y aplica `xfade` (video) +
  `acrossfade` (audio) contra ella con `offset=0`, produciendo el efecto
  de entrada con el filtro `xfade` exigido por la documentación.
- **walkout:** mismo mecanismo, pero envuelto con `reverse`/`areverse`
  (ya disponibles como operaciones generales en `OG`) antes y después del
  `xfade`/`acrossfade`, para lograr el fundido de **salida** sin
  necesitar conocer la duración total de la secuencia (el truco
  reverse→xfade(offset=0)→reverse evita ese problema).

**Alcance declarado explícitamente en el código:** esta implementación
funde cada Stream contra una fuente negra/silenciosa propia, no contra el
clip vecino real de la secuencia. Un `xfade` cruzado entre dos Streams de
contenido distinto requeriría registrar esa dependencia en
`countConsumers()` (Paso 1) para generar los `split` correspondientes;
se deja documentado como extensión futura en los comentarios del propio
`ChainBuilder.h`/`.cpp`.

`preview_module.py` no requirió cambios: ya reenvía `chain_base` de forma
genérica (ver `_insertar_op_en_chain`), por lo que cualquier fragmento de
`xfade`/`acrossfade` insertado por `ChainBuilder` se preserva
transparentemente a través de la previsualización.

- Archivos tocados: `ChainBuilder.h`, `ChainBuilder.cpp`.

---

## Resumen de archivos modificados
- `main.cpp`
- `ChainBuilder.h`
- `ChainBuilder.cpp`
- `Stream.h`
- `Stream.cpp`
- `Loader.h`
- `Loader.cpp`
- `VideoProject.h`

`PreviewBridge.h/.cpp`, `Spec.h/.cpp`, `VideoProject.cpp`,
`preview/preview_module.py` y `Settings.h` quedan sin cambios.
