#include "../include/supportOperatore.h"
void gestisci_pausa(int sem_id, MemoriaCondivisa *mem, int mio_ruolo, int *counter_pause)
{
    int in_pausa = 0;

    sem_wait(sem_id, SEM_MUTEX_SHM);
    if (*counter_pause < mem->max_pause && mem->operatori_attivi[mio_ruolo] > 1)
    {
        mem->operatori_attivi[mio_ruolo]--;
        mem->statistiche_day.tot_pause++;
        (*counter_pause)++;
        in_pausa = 1;
        //printf("[OPERATORE %d] Vado in pausa! (Pausa %d di %d). Colleghi rimasti: %d\n", getpid(), *counter_pause, mem->max_pause, mem->operatori_attivi[mio_ruolo]);
    }
    sem_signal(sem_id, SEM_MUTEX_SHM); 

    if (in_pausa)
    {
        usleep(500000); // Simulazione pausa
        
        sem_wait(sem_id, SEM_MUTEX_SHM);
        mem->operatori_attivi[mio_ruolo]++;
        sem_signal(sem_id, SEM_MUTEX_SHM);

        //printf("[OPERATORE %d] Fine pausa. Torno al bancone. Colleghi attivi: %d\n", getpid(), mem->operatori_attivi[mio_ruolo]);
    }
    else
    {
        usleep(1000); 
    }
}
void gestisci_stazione(int msg_id, int sem_id, MemoriaCondivisa *mem, int mio_ruolo, long mtype_coda, int avg_srvc_time)
{
    int counter_pause_fatte = 0;
    
    while (mem->mensa_aperta)
    {
        MsgStazioni msg;

        if (msgrcv(msg_id, &msg, MSGSTAZIONI_DATA_SIZE, mtype_coda, IPC_NOWAIT) != -1)
        {
            unsigned int tempo = calcola_tempo_servizio(avg_srvc_time, 50, mem);
            usleep(tempo);
            
            msg.mtype = msg.pid_utente;
            msgqueue_send(msg_id, &msg, MSGSTAZIONI_DATA_SIZE);
        }
        else
        {
            gestisci_pausa(sem_id, mem, mio_ruolo, &counter_pause_fatte);
        }
    }
}
void gestisci_cassa(int msg_id, int sem_id, MemoriaCondivisa *mem, int mio_ruolo)
{
    int counter_pause_fatte = 0;
    int check_guasto = 0;
    
    while (mem->mensa_aperta)
    {
        if (mem->casse_bloccate)
        {
            if (!check_guasto)
            {
                printf("[CASSIERE %d] ⚠️ GUASTO: Sistema bloccato, impossibile emettere scontrini...\n", getpid());
                check_guasto = 1;
            }
            usleep(50000);
            continue;
        }
        else if (check_guasto)
        {
            printf("[CASSIERE %d] RIPRISTINO: Torno operativo!\n", getpid());
            check_guasto = 0;
        }

        MsgCassa msg;
        if (msgrcv(msg_id, &msg, MSGCASSA_DATA_SIZE, MSGQUEUE_REQUEST_TYPE, IPC_NOWAIT) != -1)
        {
            unsigned int tempo = calcola_tempo_servizio(mem->avg_srvc_cassa, 50, mem);
            usleep(tempo);

            float totale = ((float)msg.num_primi * mem->price_primi) + ((float)msg.num_secondi * mem->price_secondi) + ((float)msg.num_coffee * mem->price_coffee);
            
            // scontozzo
            if (msg.tipo_ticket == UTENTE_W_TICKET)
                totale = totale * 0.80f; 

            MsgCassa ricevuta;
            ricevuta.mtype = msg.pid_utente; 
            ricevuta.totale = totale;
            msgqueue_send(msg_id, &ricevuta, MSGCASSA_DATA_SIZE);

            sem_wait(sem_id, SEM_MUTEX_SHM);
            mem->statistiche_day.ricavo += totale;
            sem_signal(sem_id, SEM_MUTEX_SHM);
        }
        else
        {
            gestisci_pausa(sem_id, mem, mio_ruolo, &counter_pause_fatte);
        }
    }
}