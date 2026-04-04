#ifndef COMMON_H
#define COMMON_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "config.h"

typedef enum
{
    TYPE_INT,
    TYPE_FLOAT
} TipoParametro;

typedef struct {
    const char *chiave;
    void *indirizzo_variabile;
    TipoParametro tipo;
} MappaConfig;

/**
    @brief è impostato per leggere i config del responsabile mensa, magari per altri file servirà ritoccare tuttecose
*/
void leggi_config(const char *nome, Configurazione *config);

#endif