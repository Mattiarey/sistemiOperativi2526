#ifndef TYPES_H
#define TYPES_H

// non viene usato direttamente in questo header, però è un tipo, quindi credo che calzi
#include <stdio.h>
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


typedef struct {
    unsigned int utenti_serviti;
    unsigned int utenti_non_serviti;
    
    unsigned int tot_primo;
    unsigned int tot_secondo_contorno;
    unsigned int tot_dolce_caffe;
    
    unsigned int avanzati_primo;
    unsigned int avanzati_secondo_contorno;
    unsigned int avanzati_dolce_caffe;
    
    unsigned int num_operatori_attivi;
    unsigned int tot_pause;
    
    float ricavo;
    float tempo_attesa_totale;
}stats;

#endif