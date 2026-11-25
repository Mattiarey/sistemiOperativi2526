#ifndef SUPPORT_OPERATORE_H
#define SUPPORT_OPERATORE_H

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>
#include <sys/shm.h>
#include "utils.h"
#include "types.h"
#include "ipc.h"
#include "supportUtente.h"

int gestisci_pausa(int sem_id, MemoriaCondivisa *mem, int mio_ruolo, int *counter_pause, int is_sostituto);
void gestisci_stazione(int msg_id, int sem_id, MemoriaCondivisa *mem, int mio_ruolo, int *counter_pause, int is_sostituto);
void gestisci_cassa(int msg_id, int sem_id, MemoriaCondivisa *mem, int mio_ruolo, int *counter_pause, int is_sostituto);

#endif