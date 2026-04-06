#include <stdio.h>
#include <stdlib.h>
#include <sys/shm.h>
#include "../include/ipc.h"
#include "../include/types.h"

static int shared_memory_id = -1;

MemoriaCondivisa* shared_memory_init(){

    // memoria visibile ai figli, con permessi di letture e scrittura
    shared_memory_id = shmget(IPC_PRIVATE, sizeof(MemoriaCondivisa), IPC_CREAT | 0666);
    if(shared_memory_id == -1)
        ErrExit("Errorre nella creazione della memoria condivisa (funzione shmget)");

    MemoriaCondivisa* mem = (MemoriaCondivisa*) shmat(shared_memory_id, NULL, 0);
    if(mem == (void*)-1)
        ErrExit("Errore durante attach alla memoria condivisa (funzione shmat)");



    mem->utenti_serviti_tot = 0;
    mem->ricavo_totale = 0.0;
    mem->sim_attiva = 1;

    // WIP init dal config
    return mem;
}

void shared_memory_del(MemoriaCondivisa* mem){
    // detach 
    if(shmdt(mem) ==-1)
        perror("Errore shmdt");
    // remove id
    if(shmctl(shared_memory_id, IPC_RMID, NULL) == -1)
        perror("Errore shmctl RMID");
}