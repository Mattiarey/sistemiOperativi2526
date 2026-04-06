#ifndef IPC_H
#define IPC_H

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



MemoriaCondivisa* shared_memory_init(Configurazione* config);

void shared_memory_del(MemoriaCondivisa* mem);


#endif