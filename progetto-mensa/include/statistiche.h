#ifndef STATISTICHE_H
#define STATISTICHE_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <types.h>

#define STATS_DAY 0
#define STATS_TOT 1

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