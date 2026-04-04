#ifndef TYPES_H
#define TYPES_H

// non viene usato direttamente in questo header, però è un tipo, quindi credo che calzi
#include <sys/types.h>

#include <stdlib.h>
#include <errno.h>
#include <string.h>

#define ErrExit(msg) do { \
    fprintf(stderr, "[%s:%d] Errore: %s - %s\n", __FILE__, __LINE__, msg, strerror(errno)); \
    exit(EXIT_FAILURE); \
} while (0)

// tipi delle stazioni nella mensa
typedef enum {
    STAZIONE_PRIMI = 0,
    STAZIONE_SECONDI,
    STAZIONE_CAFFE,
    STAZIONE_CASSA,
    NUM_STAZIONI
} TipoStazione;

// categorie utenti
typedef enum {
    UTENTE_WO_TICKET = 0,
    UTENTE_W_TICKET
} TipoUtente;

#endif