Ultima modificación anterior a 2026

# Requisitos
## Requisitos Objetivos: 
- **RO-01**: Un sistema que automatice la planeación, producción, distribución, análisis y mejora de contenidos de diferentes creadores; así también gestionará dichos creadores como integrantes de networks y gestionará networks enteras. Pensado sólo para el administrador de la productora.
- **RO-02**: Un intérprete a disposición del sistema que automatice los procesos del contenido a partir de una rutina de contenido.

## Requisitos Funcionales:
- **RF-01**: Registrar, consultar, modificar y eliminar una network
- **RF-02**: Registrar, consultar, modificar y eliminar un creador
- **RF-03**: Registrar, consultar, modificar y eliminar rutina
- **RF-04**: Asociar y desasociar creador de una network
- **RF-05**: Asociar y desasociar rutina de un creador
- **RF-06**: Generar reporte de rutina
- **RF-07**: Validar estructura de rutina
- **RF-08**: Crear archivo ICS
- **RF-09**: Añadir nuevas operaciones al intérprete

## Requisitos No-Funcionales
- **RNF-01**: El sistema debe ser escalable y mantenible, siguiendo el paradigma de POO y manteniendo una estructura modular.
- **RNF-02**: El sistema debe ser programado en C++
- **RNF-03**: El intérprete debe ser programado en python

## Requisitos de interfaz
- **RI-01**: La interfaz debe ser realizada con la librería QT6

## Requisitos de reglas de negocio
- **RRN-01**: Una rutina no puede ser agregada hasta que su estructura sea validada por el sistema.

## Requisitos de intérprete
[Ir a SRS de intérprete](./Análisis%20de%20software%20-%20Intérprete.md)

## Casos de uso
- **UC-01**: Crear nueva Network
- **UC-02**: Registrar Creador
- **UC-03**: Diseñar Rutina de Contenido
- **UC-04**: Asociar Creador a Network
- **UC-05**: Asociar Rutina a Creador
- **UC-06**: Generar Reporte de Rutina

### Diagrama de casos de uso

### Formatos de Descripción de caso de uso

## Historias de usuario
- Como productor de contenido, quiero poder diseñar una rutina junto al creador, para estandarizar el contenido que automatizaremos.
- Como creador, quiero recibir un reporte de rutina claro, para entender cómo se estructurará mi contenido.
- Como analista, quiero poder visualizar los resultados por ciclo, para mejorar las estrategias de distribución.

## Diagrama de actividades

# Modelo de información

Network:
- ID de Network
- IDs de Creador
- Temática: listado que describe los temas y nichos recurrentes en la network.

Creador:
- Nombre
- Datos de contacto
- URLs de canales de distintas plataformas 
- Temáticas: listado que describe los temas y nichos recurrentes.
- Descripción breve.
- IDs de Rutina

Rutina:
- Objetivo
- Público meta
- Concepto núcleo/premisa
- ID de Rutina
- IDs de Rutinas secundarias
- Enlaces a documentos en la nube de:
  - identidad visual 
  - formato técnico
  - desarrollo de contenido
- Longitud del ciclo (número de semanas)
- Archivo .ics de calendarización
- Enlace a documento en la nube de estrategia de distribución 

# Proceso de ingeniería de software -  Modelo escogido
