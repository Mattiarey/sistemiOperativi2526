#ifndef IPC_H
#define IPC_H

#include <sys/msg.h>
#include <sys/sem.h>
#include "types.h"
#include "config.h"
#include "statistiche.h"
#include <unistd.h>

// message queue
#define MSGQUEUE_REQUEST_TYPE 1L
#define MSGQUEUE_PRIMI_TYPE 2L
#define MSGQUEUE_SECONDI_TYPE 3L
#define MSGQUEUE_CAFFE_TYPE 4L

#define MSGQUEUE_RESPONSE_TYPE(pid) ((long)(pid))
#define MSGCASSA_DATA_SIZE (sizeof(MsgCassa) - sizeof(long))
#define MSGSTAZIONI_DATA_SIZE (sizeof(MsgStazioni) - sizeof(long))

#define SEM_GRUPPI_START NUM_SEMAFORI
#define MSG_READY_TYPE 99L

#define MAX_GRUPPI 1500

typedef struct
{
    long mtype;
    pid_t pid_utente;
    int id_gruppo;
    int num_primi;
    int num_secondi;
    int num_coffee;
    TipoUtente tipo_ticket;
    float totale;
    int esito;
} MsgCassa;

typedef struct
{
    long mtype;
    pid_t pid_utente;
    int id_gruppo;
    
} MsgStazioni;

// shared memory

typedef struct
{
    int porzioni_primi_rimanenti[MAX_OPZ_MENU];
    int porzioni_secondi_rimanenti[MAX_OPZ_MENU];
    // dolci/caffe infiniti
    int tavoli_liberi;
    int utenti_in_coda;
    stats statistiche_day;

    long long n_nano_secs;
    int avg_srvc_primi;
    int avg_srvc_secondi;
    int avg_srvc_coffee;
    int avg_srvc_cassa;

    // Prezzi, per  ora presuppongo che i prezzi siano fissi divisi per categoria
    float price_primi;
    float price_secondi;
    float price_coffee;

    // Segnali di stato
    int giorno_in_corso;
    int sim_attiva;
    int mensa_aperta;

    int componenti_gruppo[MAX_GRUPPI];
    int arrivati_in_cassa[MAX_GRUPPI];
    int operatori_attivi[NUM_STAZIONI + 1];
    int max_pause;

    // Per stoppare la cassa da altro eseguibile
    int casse_bloccate;
    int stop_duration;

    int operatore_in_pausa_ruolo[NUM_STAZIONI + 1];
    int rientri_in_attesa[NUM_STAZIONI + 1];

    int utenti_totali;

    Menu menu_mensa;

    int n_new_users;

    unsigned int operatori_attivi_sim;

    int ruolo_operatore[];
} MemoriaCondivisa;

typedef struct
{
    long mtype;
    pid_t pid_mittente;
} MsgReady;


typedef enum
{
    SEM_SYNC = 0,
    SEM_MUTEX_SHM,
    SEM_STAZ_PRIMI,
    SEM_STAZ_SECONDI,
    SEM_STAZ_CAFFE,
    SEM_STAZ_CASSA,
    SEM_TAVOLI,
    SEM_INIZIO_GIORNO,
    SEM_FINE_GIORNO,
    SEM_GIORNO_CONCLUSO,
    SEM_LETTORE_TICKET,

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

MemoriaCondivisa *shared_memory_init(Configurazione *config, int *shm_id_out);

void shared_memory_del(MemoriaCondivisa *mem, int shm_id);

int msgqueue_init(void);

void msgqueue_del(int msg_id);

void msgqueue_send(int msg_id, const void* msg, size_t data_size);

int msgqueue_send_nonblocking(int msg_id, const void* msg, size_t data_size);

void msgqueue_recv(int msg_id, const void* msg, size_t data_size, long mtype);

int semafori_init(Configurazione *config);

void semafori_del(int sem_id);

void sem_wait(int sem_id, int sem_num);

void sem_signal(int sem_id, int sem_num);

/**
 * @return 0 se la mensa ha chiuso, 1 se è andato tutto bene
 * 
 */
int attendi_in_coda_non_bloccante(int sem_id, int sem_num, MemoriaCondivisa *mem);


/**
 * @brief 
 * 
 * @param msg_id 
 * @param msg_ptr 
 * @param msg_size 
 * @param mtype 
 * @param mem 
 * @return 1 se il messaggio è arrivato, 0 se la mensa ha chiuso
 */
int attendi_messaggio_non_bloccante(int msg_id, void *msg_ptr, size_t msg_size, long mtype, MemoriaCondivisa *mem);

void pulisci_ipc_fine_giorno(int sem_id, int msg_id);

#endif