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

int semafori_init(Configurazione *config){
    int sem_id = semget(IPC_PRIVATE, NUM_SEMAFORI, IPC_CREAT | 0666);
    if(sem_id == -1)
        ErrExit("Errore semget per i semafori");
    
    union semun arg;

    // init semaforo sync a 0
    arg.val = 0;
    if(semctl(sem_id, SEM_SYNC, SETVAL, arg) == -1)
        ErrExit("Errore init SEM_SYNC");
    
    // init mutex
    arg.val = 1;
    if(semctl(sem_id, SEM_MUTEX_SHM, SETVAL, arg) == -1)
        ErrExit("Errore init SEM_MUTEX_SHM");

    // init stazioni 
    // dovrei mettere ErrExit pure qui ma si vedrà dopo
    arg.val = config->nof_wk_seats_primi;
    semctl(sem_id, SEM_STAZ_PRIMI, SETVAL, arg);

    arg.val = config->nof_wk_seats_secondi;
    semctl(sem_id, SEM_STAZ_SECONDI, SETVAL, arg);

    arg.val = config->nof_wk_seats_coffee;
    semctl(sem_id, SEM_STAZ_CAFFE, SETVAL, arg);

    arg.val = config->nof_wk_seats_cassa;
    semctl(sem_id, SEM_STAZ_CASSA, SETVAL, arg);

    // init posti a sedere
    arg.val = config->nof_table_seats;
    semctl(sem_id, SEM_TAVOLI, SETVAL, arg);


    printf("[IPC] Semafori inizializzati con successo. (ID: %d)\n", sem_id);
    return sem_id;
}

void semafori_del(int sem_id) {
    if (semctl(sem_id, 0, IPC_RMID) == -1) {
        perror("Errore rimozione semafori");
    } else {
        printf("[IPC] Semafori deallocati con successo.\n");
    }
}

// come dalla teoria, tenta di prendere un posto da quelli disponibili
void sem_wait(int sem_id, int sem_num){
    struct sembuf sops;
    sops.sem_num = (unsigned short)sem_num;
    sops.sem_op = -1;
    sops.sem_flg = 0;

    if(semop(sem_id, &sops, 1) == -1)
        perror("Errore sem_wait");
}

// come dalla teoria, ritorna un posto
void sem_signal(int sem_id, int sem_num){
    struct sembuf sops;
    sops.sem_num = (unsigned short)sem_num;
    sops.sem_op = 1;
    sops.sem_flg = 0;

    if(semop(sem_id, &sops, 1) == -1)
        perror("Errore sem_signal");
}