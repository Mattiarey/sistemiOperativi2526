#ifndef STATISTICHE_H
#define STATISTICHE_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <types.h>

#define STATS_DAY 0
#define STATS_TOT 1

typedef struct {
    unsigned int utenti_serviti;
    unsigned int utenti_non_serviti;
    int utenti_rinunciatari_coda;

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
    float tempo_attesa_stazione[NUM_STAZIONI];
    unsigned int utenti_stazione[NUM_STAZIONI];
} stats;

/**
 * @brief serve a stampare le statistiche sia giornaliere che totali
 * 
 * @param statistiche 
 * @param giorno giorno della simulazione
 * @param tipo usare macro
 */
void stampaStats(stats statistiche, int giorno, int tipo);
void creaStatsTotali(stats daily, stats* tot);
void resetStats(stats* statistiche);
void initCSV(const char* path);
void scriviStatsCSV(const char* path, stats statistiche, int giorno, int tipo);
#endif