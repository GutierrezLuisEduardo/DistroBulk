#ifndef SETTINGS_H
#define SETTINGS_H

#include <set>
#include <queue>
#include <string>
#include <vector>
#include <sstream>
#include <algorithm>
#include <unordered_map>
#include <unordered_set>
#include <yaml-cpp/yaml.h>
#include <functional>
#include "utils.h"
#include "Stream.h"
#include "VideoProject.h"
#include "./subprojects/nlohmann_json-3.12.0/single_include/nlohmann/json.hpp"
// #include <nlohmann/json.hpp>

// Default A/V Settings
std::unordered_map<std::string,std::string> DAVS = {
  {"NCHANNELS", "2"},
  {"ACODEC", "aac"},
  {"VCODEC", "libx264"},
  {"FPS", "30"},
  {"SAMPLERATE", "96000"},
  {"WIDTH", "1920"},
  {"HEIGHT", "1080"},
  {"COLORSPACE", "bt709"},
  {"CONTAINER", "mkv"},
  {"LUFS", "-14"},
  {"BITRATE", "400k"}
};

/* Operaciones especiales:
OM - Mask, OD - Disposal, OS - Sobrepuestas, OG - Generales
Las operaciones sobrepuestas, aplíquense para audio/video,
suponen aplicar una operación complementaria de video/audio con fines
de sincronización.*/
std::unordered_set<std::string> OM = {"maskedmerge"}, OD = {"xstack",\
  "overlay"}, OS = { "trim","atrim","setpts","asetpts","loop","fade",\
  "afade","aloop","reverse","areverse"}, OG = {"eq","exposure","hue",\
  "selectivecolor","colortemperature","lut3d","tmix","blend","dblur",
  "colorchannelmixer","geq","vignette","colorize","vibrance","gblur",
  "monochrome","negate","chromakey","avgblur","bilateral","unsharp",
  "varblur","crop","scale","pad","rotate","transpose","trim","atrim",
  "fade","afade","setpts","asetpts","loop","aloop","null","areverse",
  "anull","reverse","smartblur"};


/* IMPORTANTE: Para resolver el problema de no poder introducir operaciones "nuevas", se requiere incluir de este lado sólo el nombre deseado de las operaciones (ya no estarán aquí las interfaces de los comandos). Para manejar las interfaces es necesario un catálogo intermedio, clave-valor, con las interfaces correspondientes al nombre deseado de c/operación. Ej: clip_video corresponde a una entrada de interfaces para una secuencia de los comandos trim y atrim. Del lado de la GUI de ajuste, se requiere manejar la unión de comandos, precisamente como trim y atrim (equivalentes entre audio y video), para efectuar ambas operaciones con los mismos parámetros.*/

/*
### Por introducir:
- Más comandos y sus interfaces
- Optional GUI elements 'to','ro','po','lo'
- Depurar opciones de comandos y adaptar su usabilidad
- Obtener desde preset de salida, stream y archivo original:
    $WIDTH$, $HEIGHT$, $DURATION$, $SAMPLERATE$, `$FPS$`

### Descripciones de tipos de interfaz
rango - r:
  comando{r},[bottom,top,default,step]
lista - l:
  comando{l},[default,','-separated opts.]
path - p:
  comando{p},[Details,file *args,default path]
texto - t:
  comando{t},[Details,default]
texto opcional - to:
  comando{to},[Details,default,excluidos (|-separado)]
default - d:
  [Details]
texto enlazado - te:
  comando1&comando2{te},[Details,default,enlazados (&-separado)]
*/
std::unordered_map<std::string,std::string> INTERFACES = {
{"eq", "contrast{r},[-1000.0,1000.0,1.0,50];brightness{r},[-1.0,1.0,0.0,0.1];saturation{r},[0.0,3.0,1.0,0.1];gamma{r},[0.1,10.0,1.0,0.1];gamma_r{r},[0.1,10.0,1.0,0.1];gamma_g{r},[0.1,10.0,1.0,0.1];gamma_b{r},[0.1,10.0,1.0,0.1];gamma_weight{r},[0.1,10.0,1.0,0.1];eval{l},[init,frame]"},
{"exposure", "exposure{r},[-3.0,3.0,0,0.1];black{r},[-1.0,1.0,0,0.1]"},
{"hue", "h{r},[0,360,0,1];s{r},[-10,10,1,1];b{r},[-10,10,0,0.1]"},
{"selectivecolor", "correction_method{l},[absolute,relative];psfile{p},[Archivo ASV, *.asv, /home/luise/Escritorio/DistroBulk/Interpreter/NULL.asv]"},
{"colortemperature", "temperature{r},[1000,40000,6500,500];mix{r},[0,1,1,0.1];pl{r},[0,1,0,1]"},
{"lut3d", "interp{l},[nearest,trilinear,tetrahedral,pyramid,prism];file{p},[Archivo LUT3D, *.3dl *.cube *.dat *.m3d *.csp,/home/luise/Escritorio/DistroBulk/Interpreter/NULL.cube]"},
{"tmix", "frames{r},[1,1024,3];weights{l},[1 1 1,0.5 0.5 0.5,0.1 0.1 0.1,2 2 2];scale{r},[0,32767,0,1];planes{l},[1,2,4,8,3,5,6,7,15]"},
{"blend", "all_mode{l},[addition,and,average,bleach,burn,darken,difference,divide,dodge,exclusion,extremity,freeze,geometric,glow,grainextract,grainmerge,hardlight,hardmix,hardoverlay,harmonic,heat,interpolate,lighten,linearlight,multiply,multiply128,negation,normal,or,overlay,phoenix,pinlight,reflect,screen,softdifference,softlight,stain,subtract,vividlight,xor],all_opacity{r},[0,1,1,0.1],all_expr{to},[Expresión para mezclar todos los componentes,NONE,NONE]"},
{"colorchannelmixer", "rr{r},[-2,2,1,0.1];rg{r},[-2,2,0,0.1];rb{r},[-2,2,0,0.1];ra{r},[-2,2,0,0.1];gr{r},[-2,2,0,0.1];gg{r},[-2,2,1,0.1];gb{r},[-2,2,0,0.1];ga{r},[-2,2,0,0.1];br{r},[-2,2,0,0.1];bg{r},[-2,2,0,0.1];bb{r},[-2,2,1,0.1];ba{r},[-2,2,0,0.1];ar{r},[-2,2,0,0.1];ag{r},[-2,2,0,0.1];ab{r},[-2,2,0,0.1];aa{r},[-2,2,1,0.1]"},
{"geq", "lum{to},[Expresión de luma,NONE,NONE];cb{to},[Expresión de chrominance blue,NONE,NONE];cr{to},[Expresión de chrominance red,NONE,NONE];a{to},[Expresión de alpha,NONE,NONE]"},
{"vignette", "a{to},[Ingresa la expresión,NONE,NONE];x0{t},[Posición x inicial,0];y0{t},[Posición y inicial,0];mode{l},[forward,backward];eval{l},[init,frame];dither{l},[1,0];aspect{l},[1/1]"},
{"colorize", "hue{r},[0,360,0,10];saturation{r},[0,1,0.5,0.1];lightness{r},[0,1,0.5,0.1];mix{r},[0.0,1.0,1.0,0.1]"},
{"vibrance", "intensity{r},[-2,2,0,0.1];rbal{r},[-10,10,1,1];gbal{r},[-10,10,1,1];bbal{r},[-10,10,1,1];rlum{r},[0,1,0.072186,0.1];glum{r},[0,1,0.715158,0.1];blum{r},[0,1,0.212656,0.1];alternate{l},[1,0]"},
{"monochrome", "cb{r},[-1.0,1.0,0.0,0.1];cr{r},[-1.0,1.0,0.0,0.1];size{r},[1.0,10.0,1.0,0.5];high{r},[0.0,1.0,0.0,0.1]"},
{"negate", "negate{d},[Comando predefinido. Continúa.]"},
{"maskedmerge", "planes{l},[1,2,4,8,3,5,6,7,15]"},
{"chromakey", "color{t},[Color a ser reemplazado con transparencia,0XFFFFFF];similarity{r},[0.01,1.0,0.01,0.05];blend{r},[0.0,1.0,0.30,0.05]"},
{"avgblur", "sizeX{r},[0,1800,0,10];planes{l},[1,2,4,8,3,6,7,15];sizeY{r},[0,1800,0,10]"},
{"bilateral", "sigmaS{r},[0,512,0.1,5];sigmaR{r},[0,1,0.1,0.1];planes{l},[1,2,4,8,3,6,7,15]"},
{"dblur", "angle{r},[0,360,45,1];radius{r},[0,1800,5,50],planes{l},[1,2,4,8,3,6,7,15]"},
{"gblur", "sigma{r},[0,10,0.5,0.1];steps{r},[1,10,1,1];planes{l},[1,2,4,8,3,6,7,15]"},
{"smartblur", "lr{r},[0.1,5.0,1.0,0.1];ls{r},[-1.0,1.0,1.0,0.1];lt{r},[-30,30,0,1]"},
{"unsharp", "lx{l},[5,3,7,11,13,17,19,23];ly{l},[5,3,7,11,13,17,19,23];la{r},[-1.5,1.5,1.0,0.1];cx{l},[5,3,7,11,13,17,19,23];cy{l},[5,3,7,11,13,17,19,23];ca{r},[-1.5,1.5,0.0,0.1];ax{l},[5,3,7,11,13,17,19,23];ay{l},[5,3,7,11,13,17,19,23];aa{l},[-1.5,1.5,0.0,0.1]"},
{"varblur", "min_r{r},[0,254,0,1];max_r{r},[1,255,8,1];planes{l},[1,2,4,8,3,6,7,15]"},
{"crop", "w{t},[Ancho del recorte,$WIDTH$];h{t},[Alto del recorte,$HEIGHT$];x{t},[Posición en 'x',0];y{t},[Posición en 'y',0];keep_aspect{l},[0,1];exact{l},[0,1]"},
{"scale", "w{to},[Dimensión 'x' del video resultante,$WIDTH$,size];h{to},[Dimensión y del video resultante,$HEIGHT$,size];eval{l},[init,frame];interl{l},[0,1,-1];flags{l},[fast_bilinear,bilinear,bicubic,experimental,neighbor,area,bicublin,gauss,sinc,lanczos,spline,print_info,accurate_rnd,full_chroma_int,full_chroma_inp,bitexact];intent{l},[perceptual,relative_colorimetric,absolute_colorimetric,saturation];size{to},[ANCHOXALTURA de salida de video,$WIDTH$X$HEIGHT$,w|h];force_original_aspect_ratio{l},[disable,decrease,increase]"},
{"pad", "w{t},[Ancho del output,$WIDTH$];h{t},[Alto del output,$HEIGHT$];x{t},['Y' en el contenedor,0];y{t},['X' en el contenedor,0];color{t},[Color del padding,black];eval{l},[init,frame]"},
{"rotate", "a{r},[0,360,0,1];ow{l},[iw,iw/2];oh{l},[ih,ih/2];bilinear{l},[1,0];fillcolor{t},[Color del área no cubierta por la imagen rotada,black]"},
{"transpose", "dir{t},[Dirección de la transposición,1];passthrough{l},[none,portrait,landscape]"},
{"overlay", "x{t},[Posición x de la superposición,0];y{t},[Posición y de la superposición,0];eof_action{l},[pass,endall,repeat];eval{l},[frame,init];shortest{l},[0,1];format{to},[Formato de pixel,yuv420,NONE];repeatlast{l},[1,0];alpha{l},[straight,premultiplied];"},
{"xstack", "inputs{t},[Número de streams,2];layout{to},[Configuración de la disposición de cada input,0_0|w0_0,grid];grid{to},[COLUMNASXFILAS,2x1,layout];shortest{l},[0,1];fill{t},[Color de espacio no cubierto por inputs,black]"},
{"trim", "start{t},[Inicio del segmento,0];end{to},[Final del segmento,NONE,duration];duration{to},[Duración del segmento,NONE,end]"},
{"atrim", "start{t},[Inicio del segmento,0];end{to},[Final del segmento,NONE,duration];duration{to},[Duración del segmento,NONE,end]"},
{"fade", "t{l},[in,out];st{r},[0,$DURATION$,0,0.5];d{r},[0,$DURATION$,0.5,0.5];color{to},[Color del fade,black,NONE]"},
{"afade", "t{l},[in,out];st{r},[0,$DURATION$,0,0.5];d{r},[0,$DURATION$,0.5,0.5]"},
{"setpts", "expr{t},[Expresión a evaluar]"},
{"asetpts", "expr{t},[Expresión a evaluar]"},
{"loop", "loop{t},[Número de loops],time{r},[0,$DURATION$,0,0.5]"},
{"aloop", "loop{t},[Número de loops],time{r},[0,$DURATION$,0,0.5]"},
{"null", ""},
{"anull", ""},
{"reverse", ""},
{"areverse", ""}
};

#endif