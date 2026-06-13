#ifndef METADATOS_H
#define METADATOS_H
#include "metadatos.h"
#include "salidas.h"
#include "recursos.h"
#include "exceptions.h"
#include "settings.h"

// ===================== Metadatos =====================

// Metadatos - contenedor de información del video:
struct Metadatos {
  void fetchMetadata();
  Metadatos();
};

#endif