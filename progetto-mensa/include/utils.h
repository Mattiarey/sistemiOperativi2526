#ifndef COMMON_H
#define COMMON_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>

#include "config.h"
#include "ipc.h"

typedef enum
{
    TYPE_INT,
    TYPE_FLOAT
} TipoParametro;

typedef struct
{
    const char *chiave;
    void *indirizzo_variabile;
    TipoParametro tipo;
} MappaConfig;

typedef enum{
    RUOLO_NON_ASSEGNATO = 0,
    RUOLO_PRIMI,
    RUOLO_SECONDI,
    RUOLO_COFFEE,
    RUOLO_CASSA
} RuoloOperatore;


/**
    @brief è impostato per leggere i config del responsabile mensa, magari per altri file servirà ritoccare tuttecose
*/
void leggi_config(const char *nome, Configurazione *config);

void leggi_menu(const char *filename, Menu *menu);

/**
 * @brief funzione helper per far partire i processi utente e operatore
 * 
 * @param exec_path path per l'eseguibile
 * @param shm_id id shared memory
 * @param sem_id id semafori
 * @param msg_id id message queue
 * @param indice numero dell'entità
 * @param ruolo usare questo paramentro solo quando va spawnato un operatore
 */
void spawn(const char *exec_path, int shm_id, int sem_id, int msg_id, int indice, const char *ruolo);

void assegna_ruoli(Configurazione *config, MemoriaCondivisa *mem);

#endif