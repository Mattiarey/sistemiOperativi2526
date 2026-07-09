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

void gestisci_pausa(int sem_id, MemoriaCondivisa *mem, int mio_ruolo, int *counter_pause);
void gestisci_stazione(int msg_id, int sem_id, MemoriaCondivisa *mem, int mio_ruolo, long mtype_coda, int avg_srvc_time);
void gestisci_cassa(int msg_id, int sem_id, MemoriaCondivisa *mem, int mio_ruolo);

#endif