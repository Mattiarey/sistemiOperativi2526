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

/**
 * @brief Ci sono veramente tanti parametri e dubito abbia senso spezzare in diverse struct, quindi leggere la consegna per una spiegazione migliore dei semplici nomi
 *  Importante stampare una statistica al giorno per le cose non medie, anche se pure quelle ha senso stamparle giornalmente
 */
typedef struct {
    unsigned int utenti_serviti;
    unsigned int utenti_non_serviti;
    float media_serviti_day;
    float media_non_serviti_day;
    
    unsigned int tot_primo;
    unsigned int tot_secondo_contorno;
    unsigned int tot_dolce_caffe;
    // il totale totale è facilmente calcolabile, quindi non ha senso salvarselo qui

    unsigned int avanzati_primo;
    unsigned int avanzati_secondo_contorno;
    unsigned int avanzati_dolce_caffe;

    float media_primo;
    float media_secondo_contorno;
    float media_dolce_caffe;
    float avanzati_media_primo;
    float avanzati_media_secondo_contorno;
    float avanzati_media_dolce_caffe;

    float tempo_medio_attesa_sim;
    float tempo_medio_attesa_day;

    unsigned int num_operatori_attivi_day;
    unsigned int num_operatori_attivi_sim;

    unsigned int tot_pause_sim;
    float media_pause_sim;

    float ricavo_day;
    float ricavo_sim;
    float ricavo_medio_sim;
}stats;

#endif