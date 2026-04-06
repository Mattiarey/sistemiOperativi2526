#include <stdio.h>
#include <stdlib.h>
#include <sys/shm.h>
#include "../include/ipc.h"
#include "../include/types.h"

static int shared_memory_id = -1;

MemoriaCondivisa* shared_memory_init(Configurazione* config){

    // memoria visibile ai figli, con permessi di letture e scrittura
    shared_memory_id = shmget(IPC_PRIVATE, sizeof(MemoriaCondivisa), IPC_CREAT | 0666);
    if(shared_memory_id == -1)
        ErrExit("Errorre nella creazione della memoria condivisa (funzione shmget)");

    MemoriaCondivisa* mem = (MemoriaCondivisa*) shmat(shared_memory_id, NULL, 0);
    if(mem == (void*)-1)
        ErrExit("Errore durante attach alla memoria condivisa (funzione shmat)");



    // 3. Inizializzazione dello stato fisico della mensa 
    mem->porzioni_primi_rimanenti = config->avg_refill_primi;
    mem->porzioni_secondi_rimanenti = config->avg_refill_secondi;
    mem->tavoli_liberi = config->nof_table_seats; // All'inizio la mensa è vuota

    // 4. Inizializzazione delle statistiche totali
    mem->utenti_serviti_tot = 0;
    mem->utenti_non_serviti_tot = 0;
    mem->piatti_erogati_primi = 0;
    mem->piatti_erogati_secondi = 0;
    mem->piatti_erogati_coffee = 0;
    mem->ricavo_totale = 0.0;
    mem->pause_effettuate_tot = 0;

    // 5. Inizializzazione dei flag di stato
    mem->giorno_in_corso = 1;
    mem->sim_attiva = 1;
    
    printf("[IPC] Shared memory inizializzata con successo (ID: %d)\n", shared_memory_id);

    return mem;
}

void shared_memory_del(MemoriaCondivisa* mem){
    // detach 
    if(shmdt(mem) ==-1)
        perror("Errore shmdt");
    // remove id
    if(shmctl(shared_memory_id, IPC_RMID, NULL) == -1)
        perror("Errore shmctl RMID");
    else 
        printf("[IPC] Memoria condivisa deallocata con successo \n");
}