#ifndef SUPPORT_UTENTE_H
#define SUPPORT_UTENTE_H

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>
#include <sys/shm.h>
#include "utils.h"
#include "types.h"
#include "ipc.h"

#define EROGAZIONE_AVVENUTA 1
#define SCORTE_ESAURITE 0
#define CHIUSURA_MENSA -1

/**
 * @brief Prende una porzione
 */
int prendi_piatto(int sem_id, int msg_id, int sem_num, int* piatti_presi, int* porzioni_rimanenti, int indice_piatto, const char* nome_piatto, MemoriaCondivisa *mem);

int prendi_caffe(int sem_id, int msg_id, int* piatti_presi, const char* nome_piatto, MemoriaCondivisa *mem);

void fine_scorte(int sem_id, int id_gruppo, MemoriaCondivisa *mem);

/**
 * @brief Controlla se ci sono tutti i componenti del gruppo per andare in cassa o se li deve aspettare
 */
int check_componenti_gruppo(int sem_id, MemoriaCondivisa *mem, int id_gruppo);

/**
 * @brief Comunica all'operatore di cassa tramite una coda di messaggi ed effettua il pagamento
 */
int pagamento(int msg_id, int vuole_primo, int vuole_secondo, int vuole_caffe, int id_gruppo, int tipo_ticket, int sem_id, int piatti_presi, MemoriaCondivisa* mem);

/**
 * @brief Trova un tavolo e consuma il pasto
 */
int consumazione(int sem_id, int *piatti_presi, MemoriaCondivisa *mem);

/**
 * @brief Assegna il ticket con 80% di probabilità
 */
int assegna_ticket();

/**
 * @brief Calcola il tempo medio di attesa in microsecondi, con la variazione richiesta.
 * Formula: Tfinale = Tmedio + DEcasuale
 * 
 */
unsigned int calcola_tempo_servizio(int tempo_medio_sec, int variazione_percentuale, MemoriaCondivisa *mem);

#endif