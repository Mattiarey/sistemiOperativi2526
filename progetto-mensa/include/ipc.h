#ifndef IPC_H
#define IPC_H

#include <sys/sem.h>
#include "types.h"
#include "config.h"

// message queue
typedef struct
{
    long mtype;
    pid_t pid_utente;
    int num_primi;
    int num_secondi;
    int num_caffe;
    TipoUtente tipo_ticket;
    int id_gruppo;
} MsgCassa;

// shared memory

typedef struct
{
    int porzioni_primi_rimanenti;
    int porzioni_secondi_rimanenti;
    // dolci/caffe infiniti
    int tavoli_liberi;

    // Statistiche Globali (static?)
    int utenti_serviti_tot;
    int utenti_non_serviti_tot;
    int piatti_erogati_primi;
    int piatti_erogati_secondi;
    int piatti_erogati_coffee;
    float ricavo_totale;
    int pause_effettuate_tot;

    // Segnali di stato
    int giorno_in_corso;
    int sim_attiva;
} MemoriaCondivisa;

typedef enum
{
    SEM_SYNC = 0,
    SEM_MUTEX_SHM,
    SEM_STAZ_PRIMI,
    SEM_STAZ_SECONDI,
    SEM_STAZ_CAFFE,
    SEM_STAZ_CASSA,
    SEM_TAVOLI,

    NUM_SEMAFORI
} IndiceSemafori;


// UNION PRESA DAL PACCHETTO DI SLIDE 8
union semun
{
    // value for SETVAL
    int val;
    // buffer for IPC_STAT, IPC_SET
    struct semid_ds *buf;
    // array for GETALL, SETALL
    unsigned short *array;
// Linux specific part
#if defined(__linux__)
    // buffer for IPC_INFO
    struct seminfo *__buf;
#endif
};

MemoriaCondivisa *shared_memory_init(Configurazione *config);

void shared_memory_del(MemoriaCondivisa *mem);

int semafori_init(Configurazione *config);

void semafori_del(int sem_id);

void sem_wait(int sem_id, int sem_num);

void sem_signal(int sem_id, int sem_num);

#endif