#ifndef UTENTE_H
#define UTENTE_H

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>
#include <sys/shm.h>
#include "../include/utils.h"
#include "../include/types.h"
#include "../include/ipc.h"

/**
 * @brief Prende una porzione
 */
void prendi_piatto(int sem_id, int sem_num, int* piatti_presi, int* porzioni_rimanenti, const char* nome_piatto);

void prendi_caffe(int sem_id, int* piatti_presi);

void fine_scorte(int sem_id, int id_gruppo, MemoriaCondivisa *mem);


#endif