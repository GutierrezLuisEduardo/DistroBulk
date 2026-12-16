# Gestor de Networks de contenido

## Necesidad

Coordinar a varios creadores y networks de distintos giros, y llevar un seguimiento estricto de su colaboración para la producción de contenido basado en rutinas, así como un registro del progreso y éxito de las rutinas asignadas a cada uno es una tarea compleja en organización y demandante en tiempo.

Cuando el trabajo de los creadores avanza más rápido que quien los administra, el administrador se vuelve un cuello de botella para la escalabilidad de la MCN.

## Objetivo

Construir una excelente herramienta para la administración, con alto grado de eficiencia, de los activos más importantes de una MCN: las personas y la producción de contenido. Un puente entre procesos humanos y procesos técnicos.

### Key Results

1. Reduce en 80% las horas dedicadas a la administración
2. Reduce al 24% creadores con estado de ánimo descontento/desmotivado/desorientado
3. Consigue 100% de rutinas\*\* cuyo ERPPFL\* está registrado y actualizado dentro de periodo comprendido entre Planificación y Reporte de Avance
4. Permite consultar su desempeño personal del Sprint al 100% de los creadores
5. Permite análisis histórico del 100% de rutinas

## Historias de Usuario

<!-- Yo como ACTOR quiero NECESIDAD para FINALIDAD -->

| Actor | Necesidad/Interés | Finalidad | MoSCoW |
|             - |                                                                             - |                                                               - | - |
| Root          | CRUD de Administrador                                                         | Tener control sobre personal de gestión                         | M |
| Root          | Respaldar información                                                         | Asegurar integridad de información importante para la MCN       | M |
| Root          | Restaurar información                                                         | Asegurar reintegración de información importante para la MCN    | M |
| Administrador | Listado de todo creador bajo la MCN                                           | Conocer estado actual para activos de la MCN                    | M |
| Administrador | Servir a cada creador un calendario sincronizado con el sistema               | Mantener sincronía al alcance su aplicación de calendario       | M |
| Administrador | Listado de toda network bajo la MCN                                           | Conocer estado actual para activos de la MCN                    | M |
| Administrador | Listado de todo creador bajo determinada network                              | Conocer estado actual para activos de la MCN                    | M |
| Administrador | Listado de toda rutina bajo la MCN                                            | Conocer estado actual para activos de la MCN                    | M |
| Administrador | Listado de toda rutina bajo determinada network                               | Conocer estado actual para activos de la MCN                    | M |
| Administrador | Listado de toda rutina bajo determinado creador                               | Conocer estado actual para activos de la MCN                    | M |
| Administrador | Listado de todo canal de distribución bajo la MCN                             | Conocer estado actual para activos de la MCN                    | M |
| Administrador | Listado de toda canal de distribución bajo determinada network                | Conocer estado actual para activos de la MCN                    | M |
| Administrador | CRUD de creador                                                               | Mantener información al día                                     | M |
| Administrador | CRUD de canal de distribución                                                 | Mantener información al día                                     | M |
| Administrador | CRUD de network                                                               | Mantener información al día                                     | M |
| Administrador | CRUD de rutina                                                                | Mantener información al día                                     | M |
| Administrador | Declarar la publicación de un producto                                        | Comenzar seguimiento para producción de una rutina en el Sprint | M |
| Administrador | Histórico de rendimiento de rutina                                            | Toma de decisiones basada en precedentes                        | M |
| Administrador | Histórico de rendimiento de creador                                           | Toma de decisiones basada en precedentes                        | M |
| Administrador | Reporte de toda rutina                                                        | Auditar el valor y rendimiento de una rutina                    | M |
| Administrador | Panel rápido de problemas, eventos próximos, notificaciones y gráficas útiles | Tener acontecimientos importantes bien medidos y presentes      | M |
| Administrador | Histórico de rendimiento de network                                           | Toma de decisiones basada en precedentes                        | S |
| Administrador | Reporte de toda rutina bajo una network                                       | Auditar el valor y rendimiento de una rutina                    | S |
| Administrador | Histórico de versiones de rutina (ERPPFL y YAML)                              | Toma de decisiones basada en precedentes                        | S |
| Administrador | Calendario de eventos, deadlines, reuniones                                   | Visualizar compromisos a lo largo del tiempo                    | S |
| Administrador | Generar ics de todo evento                                                    | Disponer de eventos en otros sistemas                           | C |
| Administrador | Validación para YAML de rutina                                                | Enterarme de toda rutina que necesite corrección                | C |
| Administrador | Generar VCF de todo contacto                                                  | Disponer de medios de contacto, clasificados, en otros sistemas | C |
| Administrador | Almacenar multimedia de etapa de grabación                                    | Edición disparada por estatus de avance                         | W |
| Administrador | Desencadenar edición automatizada para material de grabación revisado         | Acelerar proceso de producción                                  | W |
| Creador       | Conocer fortalezas y áreas de oportunidad                                     | Motivarme/guiarme para mejorar en mi producción de contenido    | M |
| Creador       | Conocer mi rendimiento personal durante sprint                                | Motivarme/guiarme para mejorar en mi producción de contenido    | S |
| Creador       | Conocer mi rendimiento frente a creadores similares                           | Motivarme/guiarme para mejorar en mi producción de contenido    | S |
| Creador       | Conocer mi avance histórico dentro de la MCN                                  | Motivarme/guiarme para mejorar en mi producción de contenido    | S |
| Creador       | Enviar sugerencias/quejas                                                     | Comunicar cualquier inquietud de manera rápida                  | S |
| Creador       | Reportar mi avance en las distintas etapas de producción                      | Notificar mi avance de cara al Reporte de Avance                | C |
| Creador       | Reportar estado de ánimo                                                      | Comunicar mi experiencia este sprint                            | C |
| Creador       | Declarar la publicación de un producto                                        | Comenzar seguimiento para producción de una rutina en el Sprint | C |
| Creador       | Agendar una cita                                                              | Comunicar cualquier inquietud cara a cara                       | C |
| Creador       | Probar rutinas desde el navegador                                             | Saber si el material grabado se acopla a la rutina              | W |
| Creador       | Descargar material editado tras ser notificado                                | Avanzar a la siguiente etapa de la rutina en cuanto sea posible | W |
| Visitante     | Información del proyecto                                                      | Entender qué es DistroBulk, cómo opera y cómo puede ayudarme    | S |
| Visitante     | Información de contacto                                                       | Comunicarme con la persona adecuada en mi medio preferido       | S |

## Requisitos No-Funcionales

1. Nivel de acceso mínimo para Creador y Visitante
2. Uso de MVC para separación de responsabilidades
3. Notificaciones sujetas a tiempo de sprint, por correo
4. Fácilmente migrable de servicios (BD, correo, etc)
5. Acceso mediante whitelist
6. Consultas parametrizadas
7. Rate limiting
8. Doble token de autenticación (uno para renovar, con periodo de vida de 1 mes, otro de sesión con duración de 15 minutos). Token con sólo UUID y rol (no debe llevar correo y menos hash de contraseña)
9. Operaciones CRUD por lote
10. Atajos de teclado para administrador
11. 2FA
12. Interfaz minimalista (no saturada, menos de texto, aún así no reducida en funcionalidad)
13. UUID aleatorizada
14. Aquí irían detalles del servicio de calendarios sincronizables

# Reglas de negocio



## Diagrama de despliegue

## Diagrama de componentes

# Modelo de información

Network:
- ID de Network
- Nombre
- Fecha creación
- Temática
- Descripción
- Cantidad de creadores
- Cantidad de rutinas
- Cantidad de videos mensuales
- Estado de ánimo general
- Cantidad de problemas
- Prioridad/Importancia para MCN

Rutina: 
- ID rutina
- ID público meta
- ID objetivo
- ID convención de estilo\*\*\*
- Longitud de sprint (en número de semanas)
<!-- Puede que no haya plantillaYAML si se basa en transcrito, con edición por símbolos (una rutina YAML puede ser un símbolo, pero estaría usando varias rutinas YAML) -->
- basadaEnTranscrito: bool
- plantillaYAML
- Versión de rutina (cambios en ERPPFL son menores, en YAML son mayores)

Estado_Rutina
- ID de creador
- ID de rutina
- ID de estado

Distribución_Rutina
- ID rutina
- ID canal de distribución

Network_Rutina
- ID network
- ID rutina

Network_Creador
- ID network
- ID creador

Creador_Rutina
- ID creador
- ID rutina

Canal_distribución
- ID canal
- ID cliente/admin
- ID tipo
- ID plataforma
- ID alcance
- URL

Categorización_Rutinas
- ID rutina
- ID categoría
- Versión rutina

Categorización_Creadores
- ID creador
- tipo: 1|2 : personal traits, tipo contenido
- ID personal_trait/tipo

Producto
- ID producto
- ID rutina
- ID creador
- ID network
- ID tipo
- Fecha Publicación

Producto_Canales
- ID producto
- ID canal

Rendimiento_Rutina
- ID criterio
- ID rutina
- Fecha de última actualización

Creador:
- ID creador
- Nombres
- Correo
- Teléfono
- País
- Alcance
- Descripción breve
- Edad
- Años con MCN
- Monetiza: bool

Prioridad_Creadores
- ID creador
- Prioridad (1-10)

Prioridad_Networks
- ID network
- Prioridad (1-10)

Prioridad_Rutinas
- ID rutina
- Prioridad (1-10)

<!-- Explorar si esto vale la pena o si convención de estilo debería ser un simple image/pdf -->

Convención_estilo:
- ID convención de estilo
- Primary color
- Secondary color
- Accent color
- Primary font
- Secondary font
- Logo
- ID autor (admin|creador)
- ID imageset (nullable)
- SVG/XML de disposición\*\*\*\* (nullable)
- Versión

CEstilo_Sentimiento:
- ID Sentimiento
- ID convención de estilo

ImageSets:
- ID imageset
- URL directorio imageset (en algún almacenamiento como R2 o Supabase)

---

- \* ERPPFL: Estado, responsable, próximo paso y fecha límite
- \*\* Rutina: En el contexto del gestor, una rutina es un registro de ERPPFL y una plantilla YAML
- \*\*\* No recuerdo el nombre, pero kit de prensa, moodboard, kit visual, identidad visual. INVESTIGAR.
- \*\*\*\* Para las distintas relaciones de aspecto, la disposición de elementos del imageset
