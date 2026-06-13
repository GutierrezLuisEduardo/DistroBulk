DEFAULTAUDIOSETTINGS =  {
    "NCHANNELS": "2",
    "ACODEC": "aac",
    "SAMPLERATE": "96000",
    "CONTAINER": "m4a",
    "LUFS": "-14",
    "BITRATE": "400k"
}

DEFAULTVIDEOSETTINGS = {
    "NCHANNELS": "2",
    "ACODEC": "aac",
    "VCODEC": "libx264",
    "FPS": "30",
    "SAMPLERATE": "96000",
    "WIDTH": "1920",
    "HEIGHT": "1080",
    "COLORSPACE": "bt709",
    "CONTAINER": "mkv",
    "LUFS": "-14",
    "BITRATE": "400k"
}

# Por introducir:
# Interfaces de comandos faltantes
# Tipos de interfaz ro,po,lo que indican que la opción en cuestión será opcional
# VALORES DEL PRESET DE SALIDA, STREAM DE ENTRADA (con un pipe) Y ARCHIVO ORIGINAL DENTRO DE LOS VALORES POR DEFECTO DE CIERTAS OPCIONES EN ALGUNOS COMANDOS 
# REVISAR LA DOCUMENTACIÓN DE FFMPEG PARA IMPLEMENTAR CUALQUIER OTRO COMANDO IMPORTANTE
# REVISAR CADA COMANDO Y TERMINAR DE ADAPTARLOS. HAY COMANDOS CON OPCIONES INNECESARIAS Y MAL REPRESENTADAS, ASÍ COMO SUS VALORES.

# Descripciones de tipos de interfaz
# t: descripción, default value
# to: descripción, default value, opciones mutuamente excluyentes (separadas por '|')

INTERFACES = {
    "eq": "contrast{r}[-1000.0,1000.0,1.0,50];brightness{r}[-1.0,1.0,0.0,0.1];saturation{r}[0.0,3.0,1.0,0.1];gamma{r}[0.1,10.0,1.0,0.1];gamma_r{r}[0.1,10.0,1.0,0.1];gamma_g{r}[0.1,10.0,1.0,0.1];gamma_b{r}[0.1,10.0,1.0,0.1];gamma_weight{r}[0.1,10.0,1.0,0.1];eval{l}[init,frame]",
    "null": "",
    "anull": "",
    "exposure": "exposure{r}[-3.0,3.0,0,0.1];black{r}[-1.0,1.0,0,0.1]",
    "hue": "h{r}[0,360,0,1];s{r}[-10,10,1,1];b{r}[-10,10,0,0.1]",
    "selectivecolor": "correction_method{l}[absolute,relative];psfile{p}[Archivo ASV, *.asv, /home/luise/Escritorio/DistroBulk/Interpreter/NULL.asv]",
    "colortemperature": "temperature{r}[1000,40000,6500,500];mix{r}[0,1,1,0.1];pl{r}[0,1,0,1]",
    "lut3d": "interp{l}[nearest,trilinear,tetrahedral,pyramid,prism];file{p}[Archivo LUT3D, *.3dl *.cube *.dat *.m3d *.csp,/home/luise/Escritorio/DistroBulk/Interpreter/NULL.cube]",
    "tmix": "frames{r}[1,1024,3];weights{l}[1 1 1,0.5 0.5 0.5,0.1 0.1 0.1,2 2 2];scale{r}[0,32767,0,1];planes{l}[1,2,4,8,3,5,6,7,15]",
    "blend": "all_mode{l}[addition,and,average,bleach,burn,darken,difference,divide,dodge,exclusion,extremity,freeze,geometric,glow,grainextract,grainmerge,hardlight,hardmix,hardoverlay,harmonic,heat,interpolate,lighten,linearlight,multiply,multiply128,negation,normal,or,overlay,phoenix,pinlight,reflect,screen,softdifference,softlight,stain,subtract,vividlight,xor],all_opacity{r}[0,1,1,0.1],all_expr{to}[Expresión para mezclar todos los componentes,NONE,NONE]",
    "colorchannelmixer": "rr{r}[-2,2,1,0.1];rg{r}[-2,2,0,0.1];rb{r}[-2,2,0,0.1];ra{r}[-2,2,0,0.1];gr{r}[-2,2,0,0.1];gg{r}[-2,2,1,0.1];gb{r}[-2,2,0,0.1];ga{r}[-2,2,0,0.1];br{r}[-2,2,0,0.1];bg{r}[-2,2,0,0.1];bb{r}[-2,2,1,0.1];ba{r}[-2,2,0,0.1];ar{r}[-2,2,0,0.1];ag{r}[-2,2,0,0.1];ab{r}[-2,2,0,0.1];aa{r}[-2,2,1,0.1]",
    "geq": "lum{to}[Expresión de luma,NONE,NONE];cb{to}[Expresión de chrominance blue,NONE,NONE];cr{to}[Expresión de chrominance red,NONE,NONE];a{to}[Expresión de alpha,NONE,NONE]",
    "vignette": "a{to}[Ingresa la expresión,NONE,NONE];x0{t}[Posición x inicial,0];y0{t}[Posición y inicial,0];mode{l}[forward,backward];eval{l}[init,frame];dither{l}[1,0];aspect{l}[1/1]",
    "colorize": "hue{r}[0,360,0,10];saturation{r}[0,1,0.5,0.1];lightness{r}[0,1,0.5,0.1];mix{r}[0.0,1.0,1.0,0.1]",
    "vibrance": "intensity{r}[-2,2,0,0.1];rbal{r}[-10,10,1,1];gbal{r}[-10,10,1,1];bbal{r}[-10,10,1,1];rlum{r}[0,1,0.072186,0.1];glum{r}[0,1,0.715158,0.1];blum{r}[0,1,0.212656,0.1];alternate{l}[1,0]",
    "monochrome": "cb{r}[-1.0,1.0,0.0,0.1];cr{r}[-1.0,1.0,0.0,0.1];size{r}[1.0,10.0,1.0,0.5];high{r}[0.0,1.0,0.0,0.1]",
    "negate": "negate{d}[Comando predefinido. Continúa.]",
    "maskedmerge": "planes{l}[1,2,4,8,3,5,6,7,15]",
    "chromakey": "color{t}[Color a ser reemplazado con transparencia,0XFFFFFF];similarity{r}[0.01,1.0,0.01,0.05];blend{r}[0.0,1.0,0.30,0.05]",
    "boxblur": "",
    "avgblur": "sizeX{r}[0,1800,0,10];planes{l}[1,2,4,8,3,6,7,15];sizeY{r}[0,1800,0,10]",
    "bilateral": "sigmaS{r}[0,512,0.1,5];sigmaR{r}[0,1,0.1,0.1];planes{l}[1,2,4,8,3,6,7,15]",
    "dblur": "angle{r}[0,360,45,1];radius{r}[0,1800,5,50],planes{l}[1,2,4,8,3,6,7,15]",
    "gblur": "sigma{r}[0,10,0.5,0.1];steps{r}[1,10,1,1];planes{l}[1,2,4,8,3,6,7,15]",
    "smartblur": "lr{r}[0.1,5.0,1.0,0.1];ls{r}[-1.0,1.0,1.0,0.1];lt{r}[-30,30,0,1]",
    "unsharp": "lx{l}[5,3,7,11,13,17,19,23];ly{l}[5,3,7,11,13,17,19,23];la{r}[-1.5,1.5,1.0,0.1];cx{l}[5,3,7,11,13,17,19,23];cy{l}[5,3,7,11,13,17,19,23];ca{r}[-1.5,1.5,0.0,0.1];ax{l}[5,3,7,11,13,17,19,23];ay{l}[5,3,7,11,13,17,19,23];aa{l}[-1.5,1.5,0.0,0.1]",
    "varblur": "min_r{r}[0,254,0,1];max_r{r}[1,255,8,1];planes{l}[1,2,4,8,3,6,7,15]",
    "crop": "w{t}[Ancho del recorte,$WIDTH$];h{t}[Alto del recorte,$HEIGHT$];x{t}[Posición en 'x',0];y{t}[Posición en 'y',0];keep_aspect{l}[0,1];exact{l}[0,1]",
    "scale": "w{to}[Dimensión 'x' del video resultante,$WIDTH$,size];h{to}[Dimensión y del video resultante,$HEIGHT$,size];eval{l}[init,frame];interl{l}[0,1,-1];flags{l}[fast_bilinear,bilinear,bicubic,experimental,neighbor,area,bicublin,gauss,sinc,lanczos,spline,print_info,accurate_rnd,full_chroma_int,full_chroma_inp,bitexact];intent{l}[perceptual,relative_colorimetric,absolute_colorimetric,saturation];size{to}[ANCHOXALTURA de salida de video,$WIDTH$X$HEIGHT$,w|h];force_original_aspect_ratio{l}[disable,decrease,increase]",
    "pad": "w{t}[Ancho del output,$WIDTH$];h{t}[Alto del output,$HEIGHT$];x{t}['Y' en el contenedor,0];y{t}['X' en el contenedor,0];color{t}[Color del padding,black];eval{l}[init,frame]",
    "rotate": "a{r}[0,360,0,1];ow{l}[iw,iw/2];oh{l}[ih,ih/2];bilinear{l}[1,0];fillcolor{t}[Color del área no cubierta por la imagen rotada,black]",
    "transpose": "dir{t}[Dirección de la transposición,1];passthrough{l}[none,portrait,landscape]",
    "overlay": "x{t}[Posición x de la superposición,0];y{t}[Posición y de la superposición,0];eof_action{l}[pass,endall,repeat];eval{l}[frame,init];shortest{l}[0,1];format{to}[Formato de pixel,yuv420,NONE];repeatlast{l}[1,0];alpha{l}[straight,premultiplied];",
    "xstack": "inputs{t}[Número de streams,2];layout{to}[Configuración de la disposición de cada input,0_0|w0_0,grid];grid{to}[COLUMNASXFILAS,2x1,layout];shortest{l}[0,1];fill{t}[Color de espacio no cubierto por inputs,black]",
    "trim": "start{t}[Inicio del segmento,0];end{to}[Final del segmento,NONE,duration];duration{to}[Duración del segmento,NONE,end]"
}

class InvalidElement(Exception):
    """Clase para las excepciones ocasionadas por estructura deficiente de una rutina XML.
    Por perfeccionar."""
    def __init__(self, *args):
        self.mensaje = args 
        super().__init__(*args)

