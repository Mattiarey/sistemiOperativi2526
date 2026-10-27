#include "../include/supportUtente.h"
#define TEMPO_MANGIARE 5


int prendi_piatto(int sem_id, int msg_id, int sem_num, int *piatti_presi, int *porzioni_rimanenti, int indice_piatto, const char *nome_piatto, MemoriaCondivisa* mem)
{
    (void)nome_piatto;
    if (attendi_in_coda_non_bloccante(sem_id, sem_num, mem) == 0) {
        return CHIUSURA_MENSA;
    }

    sem_wait(sem_id, SEM_MUTEX_SHM);

    if (porzioni_rimanenti[indice_piatto] > 0)
    {
        porzioni_rimanenti[indice_piatto]--;


        sem_signal(sem_id, SEM_MUTEX_SHM);
        
        //printf("[UTENTE %d] Ordinazione \"%s\" inviata, in attesa dell'operatore.\n", getpid(), nome_piatto);

        MsgStazioni richiesta;
        richiesta.pid_utente = getpid();

        if (sem_num == SEM_STAZ_PRIMI) {
            richiesta.mtype = MSGQUEUE_PRIMI_TYPE;
        } else if (sem_num == SEM_STAZ_SECONDI) {
            richiesta.mtype = MSGQUEUE_SECONDI_TYPE;
        }

        msgqueue_send(msg_id, &richiesta, MSGSTAZIONI_DATA_SIZE);

        if (attendi_messaggio_non_bloccante(msg_id, &richiesta, MSGSTAZIONI_DATA_SIZE, getpid(), mem)) 
        {
            // Piatto ricevuto con successo
            (*piatti_presi)++;
            sem_signal(sem_id, sem_num); 

            //printf("[UTENTE %d] Ho preso: %s \n", getpid(), nome_piatto);

            return EROGAZIONE_AVVENUTA;
        } 
        else 
        {
            // La mensa ha chiuso mentre aspettavo la risposta
            // Pulizia della coda
            while(msgrcv(msg_id, &richiesta, MSGSTAZIONI_DATA_SIZE, getpid(), IPC_NOWAIT) != -1);
            
            //printf("[UTENTE %d] La mensa ha chiuso mentre ero in attesa del %s.\n", getpid(), nome_piatto);
            sem_signal(sem_id, sem_num); 
            return CHIUSURA_MENSA;
        }
    }
    else
    {
        sem_signal(sem_id, SEM_MUTEX_SHM);
        //printf("[UTENTE %d] Porzioni esaurite per il %s\n", getpid(), nome_piatto);
        
        sem_signal(sem_id, sem_num);
        return SCORTE_ESAURITE;
    }
}

int prendi_caffe(int sem_id, int msg_id, int *piatti_presi, const char* nome_piatto, MemoriaCondivisa *mem)
{
    (void)nome_piatto;
    if (attendi_in_coda_non_bloccante(sem_id, SEM_STAZ_CAFFE, mem) == 0) {
        return CHIUSURA_MENSA;
    }

    //printf("[UTENTE %d] Ordinazione \"%s\" inviata, in attesa dell'operatore\n", getpid(), nome_piatto);

    MsgStazioni richiesta;
    richiesta.pid_utente = getpid();
    richiesta.mtype = MSGQUEUE_CAFFE_TYPE;

    msgqueue_send(msg_id, &richiesta, MSGSTAZIONI_DATA_SIZE);

    if (attendi_messaggio_non_bloccante(msg_id, &richiesta, MSGSTAZIONI_DATA_SIZE, getpid(), mem)) 
    {
        // Caffè erogato correttamente
        (*piatti_presi)++;
        sem_signal(sem_id, SEM_STAZ_CAFFE);
        return EROGAZIONE_AVVENUTA;
    } 
    else 
    {
        // Pulizia della coda per messaggi arrivati in differita
        while(msgrcv(msg_id, &richiesta, MSGSTAZIONI_DATA_SIZE, getpid(), IPC_NOWAIT) != -1);
        
        //printf("[UTENTE %d] La mensa ha chiuso mentre ero in attesa del %s.\n", getpid(), nome_piatto);
        sem_signal(sem_id, SEM_STAZ_CAFFE);
        return CHIUSURA_MENSA;
    }
}


void fine_scorte(int sem_id, int id_gruppo, MemoriaCondivisa *mem)
{
    sem_wait(sem_id, SEM_MUTEX_SHM);
    mem->statistiche_day.utenti_non_serviti++;

    mem->arrivati_in_cassa[id_gruppo]++;

    if (mem->arrivati_in_cassa[id_gruppo] == mem->componenti_gruppo[id_gruppo])
    {
        for (int i = 0; i < mem->componenti_gruppo[id_gruppo] - 1; i++)
        {
            sem_signal(sem_id, SEM_GRUPPI_START + id_gruppo);
        }
    }

    sem_signal(sem_id, SEM_MUTEX_SHM);
    //printf("[UTENTE %d] Scorte esaurite. Rinuncio al pasto per oggi.\n", getpid());
}

int check_componenti_gruppo(int sem_id, MemoriaCondivisa *mem, int id_gruppo)
{
    sem_wait(sem_id, SEM_MUTEX_SHM);
    mem->arrivati_in_cassa[id_gruppo]++;

    //printf("[DEBUG GRUPPO %d] Utente %d arrivato al punto cassa (%d su %d)\n", id_gruppo, getpid(), mem->arrivati_in_cassa[id_gruppo], mem->componenti_gruppo[id_gruppo]);

    if (mem->componenti_gruppo[id_gruppo] > mem->arrivati_in_cassa[id_gruppo])
    {
        // Non sono l'ultimo, metto in attesa il semaforo del gruppo in attesa dell'ultimo componente
        sem_signal(sem_id, SEM_MUTEX_SHM);
        if (attendi_in_coda_non_bloccante(sem_id, SEM_GRUPPI_START + id_gruppo, mem) == 0) {
            return CHIUSURA_MENSA;
        }
    }
    else
    {
        //printf("[DEBUG GRUPPO %d] Gruppo al completo (%d/%d)! Andiamo tutti a pagare.\n", id_gruppo, mem->arrivati_in_cassa[id_gruppo], mem->componenti_gruppo[id_gruppo]);

        sem_signal(sem_id, SEM_MUTEX_SHM);

        // Sono l'ulitmo, libero tutti i componenti del gruppo (tranne me pk non mi sono mai messo in wait)
        for (int i = 0; i < mem->componenti_gruppo[id_gruppo] - 1; i++)
        {
            sem_signal(sem_id, SEM_GRUPPI_START + id_gruppo);
        }
    }
    return EROGAZIONE_AVVENUTA;
}

// ci sono un po' troppi parametri, conviene creare una struttura
int pagamento(int msg_id, int vuole_primo, int vuole_secondo, int vuole_caffe, int id_gruppo, int tipo_ticket, int sem_id, int piatti_presi, MemoriaCondivisa* mem)
{
    (void)piatti_presi;
    if (tipo_ticket == UTENTE_W_TICKET) {
        if (attendi_in_coda_non_bloccante(sem_id, SEM_LETTORE_TICKET, mem) == 0) {
            return CHIUSURA_MENSA; 
        }
        
        // 15 per leggere il badge
        long long nsecs_lettura = (long long)15 * (mem->n_nano_secs / 60); 
        usleep((unsigned int)(nsecs_lettura / 1000));
        
        sem_signal(sem_id, SEM_LETTORE_TICKET);
    }

    if (attendi_in_coda_non_bloccante(sem_id, SEM_STAZ_CASSA, mem) == 0) {
        return CHIUSURA_MENSA;
    }

    //printf("[UTENTE %d] È in cassa a pagare per %d piatti.\n", getpid(), piatti_presi);

    MsgCassa msg_da_inviare;
    msg_da_inviare.mtype = MSGQUEUE_REQUEST_TYPE;
    msg_da_inviare.pid_utente = getpid();
    msg_da_inviare.num_primi = vuole_primo;
    msg_da_inviare.num_secondi = vuole_secondo;
    msg_da_inviare.num_coffee = vuole_caffe;
    msg_da_inviare.id_gruppo = id_gruppo;
    msg_da_inviare.tipo_ticket = tipo_ticket;
    
    msgqueue_send(msg_id, &msg_da_inviare, MSGCASSA_DATA_SIZE);

    
    MsgCassa ricevuta;
    if (attendi_messaggio_non_bloccante(msg_id, &ricevuta, MSGCASSA_DATA_SIZE, getpid(), mem)) 
    {
        // 30s per eseguire il pagamento
        long long nsecs_pagamento = (long long)30 * (mem->n_nano_secs / 60); 
        usleep((unsigned int)(nsecs_pagamento / 1000)); 

        sem_signal(sem_id, SEM_STAZ_CASSA);
        return EROGAZIONE_AVVENUTA;
    } 
    else 
    {
        // La mensa ha chiuso prima che il cassiere inviasse la ricevuta
        while(msgrcv(msg_id, &ricevuta, MSGCASSA_DATA_SIZE, getpid(), IPC_NOWAIT) != -1);
        
        //printf("[UTENTE %d] La mensa ha chiuso prima di ricevere lo scontrino!\n", getpid());
        sem_signal(sem_id, SEM_STAZ_CASSA);
        return CHIUSURA_MENSA;
    }
}

int consumazione(int sem_id, int *piatti_presi, MemoriaCondivisa *mem)
{
    if (attendi_in_coda_non_bloccante(sem_id, SEM_TAVOLI, mem) == 0) {
        return CHIUSURA_MENSA;
    }
    //printf("[UTENTE %d] Si è seduto a mangiare!\n", getpid());

    // per mangiare un piatto mettiamo che ci vanno 5 minuti
    long long secondi_per_piatto = TEMPO_MANGIARE * 60;
    long long tempo_pasto_ns = (long long)(*piatti_presi)*secondi_per_piatto * (mem->n_nano_secs / 60);
    
    usleep((unsigned int)(tempo_pasto_ns / 1000));

    //printf("[UTENTE %d] Ha finito. Libera il tavolo e va via.\n", getpid());
    sem_signal(sem_id, SEM_TAVOLI); 

    return EROGAZIONE_AVVENUTA;
}

int assegna_ticket()
{
    int tipo_ticket = rand() % 100;
    if (tipo_ticket <= 79)
        tipo_ticket = UTENTE_W_TICKET;
    else
        tipo_ticket = UTENTE_WO_TICKET;

    return tipo_ticket;
}
unsigned int calcola_tempo_servizio(int tempo_medio_sec, int variazione_percentuale, MemoriaCondivisa *mem) {
    
    long long media_ns = (long long)tempo_medio_sec * (mem->n_nano_secs / 60);
    
    long long variazione_max = (media_ns * variazione_percentuale) / 100;
    
    long long offset = 0;
    if (variazione_max > 0) {
        offset = (rand() % (variazione_max * 2 + 1)) - variazione_max;
    }
    
    long long tempo_finale_ns = media_ns + offset;
    
    return (unsigned int)(tempo_finale_ns / 1000);
}