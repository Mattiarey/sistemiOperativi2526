#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include <stdio.h>
#include <stdlib.h>
#include <sys/msg.h>
#include <sys/shm.h>
#include "../include/ipc.h"
#include "../include/types.h"

static int shared_memory_id = -1;
static int msgqueue_id = -1;

static void semop_checked(int sem_id, struct sembuf *sops)
{
    while (semop(sem_id, sops, 1) == -1)
    {
        if (errno == EINTR)
        {
            continue;
        }
        perror("Errore semop");
        exit(EXIT_FAILURE);
    }
}

MemoriaCondivisa *shared_memory_init(Configurazione *config, int *shm_id_out)
{

    size_t dimensione_totale = sizeof(MemoriaCondivisa) + ((unsigned long)config->nof_workers * sizeof(int));

    // memoria visibile ai figli, con permessi di letture e scrittura
    shared_memory_id = shmget(IPC_PRIVATE, dimensione_totale, IPC_CREAT | 0666);
    if (shared_memory_id == -1)
        ErrExit("Errorre nella creazione della memoria condivisa (funzione shmget)");

    if (shm_id_out == NULL)
    {
        ErrExit("shm_id_out punta ad un valore NULL (funzione shmget)");
    }
    *shm_id_out = shared_memory_id;

    MemoriaCondivisa *mem = (MemoriaCondivisa *)shmat(shared_memory_id, NULL, 0);
    if (mem == (void *)-1)
        ErrExit("Errore durante attach alla memoria condivisa (funzione shmat)");

    // Inizializzazione dello stato fisico della mensa
    for(int i = 0; i < MAX_OPZ_MENU; i++)
    {

        mem->porzioni_primi_rimanenti[i] = config->avg_refill_primi;
        mem->porzioni_secondi_rimanenti[i] = config->avg_refill_secondi;
    }
    mem->tavoli_liberi = config->nof_table_seats; // All'inizio la mensa è vuota
    mem->utenti_in_coda = 0;
    
    mem->n_nano_secs = config->n_nano_secs;
    mem->avg_srvc_primi = config->avg_srvc_primi;
    mem->avg_srvc_secondi = config->avg_srvc_main_course;
    mem->avg_srvc_coffee = config->avg_srvc_coffee;
    mem->avg_srvc_cassa = config->avg_srvc_cassa;
    mem->sim_attiva = 1;

    mem->price_primi = config->price_primi;
    mem->price_secondi = config->price_secondi;
    mem->price_coffee = config->price_coffee;

    mem->max_pause = config->nof_pause;
    for(int i = 0; i <= NUM_STAZIONI; i++) 
    {
        mem->operatore_in_pausa_ruolo[i] = 0;
        mem->rientri_in_attesa[i] = 0;
    }

    mem->operatori_attivi_sim = 0;

    mem->casse_bloccate = 0; // All'inizio  nesuna è bloccata
    mem->stop_duration = config->stop_duration;

    mem->utenti_totali = config->nof_users;

    // Inizializzazione delle statistiche totali
    memset(&mem->statistiche_day, 0, sizeof(stats));

    // Inizializzazione dei flag di stato
    mem->giorno_in_corso = 1;
    mem->sim_attiva = 1;

    mem->n_new_users = config->n_new_users;

    printf("[IPC] Shared memory inizializzata con successo (ID: %d)\n", shared_memory_id);

    return mem;
}

void shared_memory_del(MemoriaCondivisa *mem, int shm_id)
{
    // detach
    if (shmdt(mem) == -1)
        perror("Errore shmdt");
    // remove id
    if (shmctl(shm_id, IPC_RMID, NULL) == -1)
        perror("Errore shmctl RMID");
    else
        printf("[IPC] Memoria condivisa deallocata con successo \n");
}

int msgqueue_init(void)
{
    msgqueue_id = msgget(IPC_PRIVATE, IPC_CREAT | 0666);
    if (msgqueue_id == -1)
    {
        ErrExit("Errore msgget per la message queue");
    }

    printf("[IPC] Message queue inizializzata con successo (ID: %d)\n", msgqueue_id);
    return msgqueue_id;
}

void msgqueue_del(int msg_id)
{
    if (msg_id == -1)
    {
        return;
    }

    if (msgctl(msg_id, IPC_RMID, NULL) == -1)
    {
        perror("Errore rimozione message queue");
    }
    else
    {
        printf("[IPC] Message queue deallocata con successo.\n");
    }
}

void msgqueue_send(int msg_id, const void* msg, size_t data_size)
{
    if (msgsnd(msg_id, msg, data_size, 0) == -1)
    {
        ErrExit("Errore msgsnd sulla message queue");
    }
}

int msgqueue_send_nonblocking(int msg_id, const void* msg, size_t data_size)
{
    if (msgsnd(msg_id, msg, data_size, IPC_NOWAIT) == 0)
        return 1;

    if (errno == EAGAIN || errno == EINTR)
        return 0;

    ErrExit("Errore msgsnd non bloccante sulla message queue");
    return 0;
}

void msgqueue_recv(int msg_id, const void* msg, size_t data_size, long mtype)
{
    while (msgrcv(msg_id, &msg, data_size, mtype, 0) == -1)
    {
        if (errno == EINTR)
            continue;
        ErrExit("Errore msgrcv sulla message queue");
    }
}

int semafori_init(Configurazione *config)
{
    int sem_id = semget(IPC_PRIVATE, NUM_SEMAFORI + MAX_GRUPPI, IPC_CREAT | 0666);
    if (sem_id == -1)
        ErrExit("Errore semget per i semafori");

    union semun arg;


    // sincronizzazione
    arg.val = 0;
    if (semctl(sem_id, SEM_SYNC, SETVAL, arg) == -1)
        ErrExit("Errore init SEM_SYNC");
    if (semctl(sem_id, SEM_INIZIO_GIORNO, SETVAL, arg) == -1)
        ErrExit("Errore init SEM_INIZIO_GIORNO");   
    if (semctl(sem_id, SEM_FINE_GIORNO, SETVAL, arg) == -1)
        ErrExit("Errore init SEM_FINE_GIORNO"); 
    if (semctl(sem_id, SEM_GIORNO_CONCLUSO, SETVAL, arg) == -1)
        ErrExit("Errore init SEM_GIORNO_CONCLUSO");
    for (int i = SEM_GRUPPI_START; i < SEM_GRUPPI_START + MAX_GRUPPI; i++)
    {
        if (semctl(sem_id, i, SETVAL, arg) == -1)
            ErrExit("Errore init semafori gruppi");
    }
    // mutex
    arg.val = 1;
    if (semctl(sem_id, SEM_MUTEX_SHM, SETVAL, arg) == -1)
        ErrExit("Errore init SEM_MUTEX_SHM");
    if (semctl(sem_id, SEM_LETTORE_TICKET, SETVAL, arg) == -1)
        ErrExit("Errore init SEM_LETTORE_TICKET");
        
    // risorse multiple
    arg.val = config->nof_wk_seats_primi;
    if (semctl(sem_id, SEM_STAZ_PRIMI, SETVAL, arg) == -1)
        ErrExit("Errore init SEM_STAZ_PRIMI");
    arg.val = config->nof_wk_seats_secondi;
    if (semctl(sem_id, SEM_STAZ_SECONDI, SETVAL, arg) == -1)
        ErrExit("Errore init SEM_STAZ_SECONDI");

    arg.val = config->nof_wk_seats_coffee;
    if (semctl(sem_id, SEM_STAZ_CAFFE, SETVAL, arg) == -1)
        ErrExit("Errore init SEM_STAZ_CAFFE");

    arg.val = config->nof_wk_seats_cassa;
    if (semctl(sem_id, SEM_STAZ_CASSA, SETVAL, arg) == -1)
        ErrExit("Errore init SEM_STAZ_CASSA");

    arg.val = config->nof_table_seats;
    if (semctl(sem_id, SEM_TAVOLI, SETVAL, arg) == -1)
        ErrExit("Errore init SEM_TAVOLI");
    

    printf("[IPC] Semafori inizializzati con successo. (ID: %d)\n", sem_id);

    return sem_id;
}

void semafori_del(int sem_id)
{
    if (semctl(sem_id, 0, IPC_RMID) == -1)
    {
        perror("Errore rimozione semafori");
    }
    else
    {
        printf("[IPC] Semafori deallocati con successo.\n");
    }
}

// come dalla teoria, tenta di prendere un posto da quelli disponibili
void sem_wait(int sem_id, int sem_num)
{
    struct sembuf sops;
    sops.sem_num = (unsigned short)sem_num;
    sops.sem_op = -1;
    sops.sem_flg = 0;

    semop_checked(sem_id, &sops);
}

// come dalla teoria, ritorna un posto
void sem_signal(int sem_id, int sem_num)
{
    struct sembuf sops;
    sops.sem_num = (unsigned short)sem_num;
    sops.sem_op = 1;
    sops.sem_flg = 0;

    semop_checked(sem_id, &sops);
}

int attendi_in_coda_non_bloccante(int sem_id, int sem_num, MemoriaCondivisa *mem) {
    
    struct sembuf sops;
    sops.sem_num = (unsigned short int)sem_num;
    sops.sem_op = -1;
    sops.sem_flg = IPC_NOWAIT;

    useconds_t attesa_us = 1000; // Parte da 1 ms

    while (mem->mensa_aperta == 1) {
        if (semop(sem_id, &sops, 1) != -1) {
            return 1;
        }
        if (errno == EAGAIN) {
            usleep(attesa_us);
            if (attesa_us < 25000) { 
                attesa_us *= 2;
            }
        } else {
            ErrExit("Errore durante l'acquisizione non bloccante del semaforo");
        }
    }
    return 0; 
}

int attendi_messaggio_non_bloccante(int msg_id, void *msg_ptr, size_t msg_size, long mtype, MemoriaCondivisa *mem) {
    int ricevuto = 0;
    useconds_t attesa_us = 1000;

    while (mem->mensa_aperta) {
        if (msgrcv(msg_id, msg_ptr, msg_size, mtype, IPC_NOWAIT) != -1) {
            ricevuto = 1;
            break;
        }
        if (errno == ENOMSG || errno == EINTR) {
            usleep(attesa_us);
            if (attesa_us < 25000) {
                attesa_us *= 2;
            }
        } else {
            ErrExit("Errore msgrcv non bloccante sulla message queue");
        }
    }

    // Controllo in extremis (se la mensa chiude ma il messaggio era appena arrivato)
    if (!ricevuto && msgrcv(msg_id, msg_ptr, msg_size, mtype, IPC_NOWAIT) != -1) {
        ricevuto = 1;
    }

    return ricevuto;
}

void pulisci_ipc_fine_giorno(int sem_id, int msg_id)
{
    MsgCassa scarto;
    while (1)
    {
        if (msgrcv(msg_id, &scarto, MSGCASSA_DATA_SIZE, 0, IPC_NOWAIT | MSG_NOERROR) == -1)
        {
            if (errno == EINTR)
                continue;
            if(errno == ENOMSG)
                break;
            ErrExit("Errore svuotamento message queue");
            
        }
    }
    
    union semun arg;
    arg.val = 0;
    for (int i = SEM_GRUPPI_START; i < SEM_GRUPPI_START + MAX_GRUPPI; i++)
    {
        if(semctl(sem_id, i, SETVAL, arg) == -1)
            ErrExit("Errore reset semafori gruppi");
    }
}