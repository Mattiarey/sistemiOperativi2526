#include "../include/supportUtente.h"

int prendi_piatto(int sem_id, int msg_id, int sem_num, int *piatti_presi, int *porzioni_rimanenti, int indice_piatto, const char *nome_piatto, MemoriaCondivisa* mem)
{
    sem_wait(sem_id, SEM_MUTEX_SHM);

    if (porzioni_rimanenti[indice_piatto] > 0)
    {
        porzioni_rimanenti[indice_piatto]--;
        sem_signal(sem_id, SEM_MUTEX_SHM);
        printf("[UTENTE %d] Ordinazione %s inviata, in attesa dell'operatore...\n", getpid(), nome_piatto);

        MsgStazioni richiesta;
        richiesta.pid_utente = getpid();

        if (sem_num == SEM_STAZ_PRIMI) {
            richiesta.mtype = MSGQUEUE_PRIMI_TYPE;
        } else if (sem_num == SEM_STAZ_SECONDI) {
            richiesta.mtype = MSGQUEUE_SECONDI_TYPE;
        } else if (sem_num == SEM_STAZ_CAFFE) {
            richiesta.mtype = MSGQUEUE_CAFFE_TYPE;
        }

        msgqueue_send(msg_id, &richiesta, MSGSTAZIONI_DATA_SIZE);

        // --- INIZIO ATTESA NON BLOCCANTE ---
        int ricevuto = 0;
        while (mem->mensa_aperta) {
            if (msgrcv(msg_id, &richiesta, MSGSTAZIONI_DATA_SIZE, getpid(), IPC_NOWAIT) != -1) {
                ricevuto = 1;
                break;
            }
            usleep(50000); // Polling per non affaticare la CPU
        }

        // Controllo "fotofinish": se il piatto arriva un millisecondo prima della chiusura
        if (!ricevuto && msgrcv(msg_id, &richiesta, MSGSTAZIONI_DATA_SIZE, getpid(), IPC_NOWAIT) != -1) {
            ricevuto = 1;
        }

        if (ricevuto) {
            (*piatti_presi)++;
            return EROGAZIONE_AVVENUTA;
        } else {
            // Svuota eventuali piatti arrivati tardi per pulire la coda
            while(msgrcv(msg_id, &richiesta, MSGSTAZIONI_DATA_SIZE, getpid(), IPC_NOWAIT) != -1);
            printf("[UTENTE %d] La mensa ha chiuso mentre ero in attesa del %s.\n", getpid(), nome_piatto);
            return CHIUSURA_MENSA;
        }
        // --- FINE ATTESA NON BLOCCANTE ---
    }
    else
    {
        sem_signal(sem_id, SEM_MUTEX_SHM);
        printf("[UTENTE %d] Porzioni esaurite per il %s ... \n", getpid(), nome_piatto);
        
        return SCORTE_ESAURITE;
    }
}

int prendi_caffe(int msg_id, int *piatti_presi, const char* nome_piatto, MemoriaCondivisa *mem)
{
    printf("[UTENTE %d] Ordinazione %s inviata, in attesa dell'operatore...\n", getpid(), nome_piatto);

    MsgStazioni richiesta;
    richiesta.pid_utente = getpid();
    richiesta.mtype = MSGQUEUE_CAFFE_TYPE;

    msgqueue_send(msg_id, &richiesta, MSGSTAZIONI_DATA_SIZE);

    // --- INIZIO ATTESA NON BLOCCANTE ---
    int ricevuto = 0;
    while (mem->mensa_aperta) {
        if (msgrcv(msg_id, &richiesta, MSGSTAZIONI_DATA_SIZE, getpid(), IPC_NOWAIT) != -1) {
            ricevuto = 1;
            break;
        }
        usleep(50000); // Polling per non affaticare la CPU
    }

    // Controllo "fotofinish": se il caffè arriva un millisecondo prima della chiusura
    if (!ricevuto && msgrcv(msg_id, &richiesta, MSGSTAZIONI_DATA_SIZE, getpid(), IPC_NOWAIT) != -1) {
        ricevuto = 1;
    }

    if (ricevuto) {
        (*piatti_presi)++;
        return EROGAZIONE_AVVENUTA;
    } else {
        // Svuota eventuali caffè arrivati tardi per pulire la coda
        while(msgrcv(msg_id, &richiesta, MSGSTAZIONI_DATA_SIZE, getpid(), IPC_NOWAIT) != -1);
        printf("[UTENTE %d] La mensa ha chiuso mentre ero in attesa del %s.\n", getpid(), nome_piatto);
        return CHIUSURA_MENSA;
    }
    // --- FINE ATTESA NON BLOCCANTE ---
}


void fine_scorte(int sem_id, int id_gruppo, MemoriaCondivisa *mem)
{
    sem_wait(sem_id, SEM_MUTEX_SHM);
    mem->statistiche_day.utenti_non_serviti++;
    mem->componenti_gruppo[id_gruppo]--;

    if (mem->arrivati_in_cassa[id_gruppo] == mem->componenti_gruppo[id_gruppo])
    {
        for (int i = 0; i < mem->componenti_gruppo[id_gruppo]; i++)
        {
            sem_signal(sem_id, SEM_GRUPPI_START + id_gruppo);
        }
    }

    sem_signal(sem_id, SEM_MUTEX_SHM);
    printf("[UTENTE %d] SCORTE ESAURITE! Rinuncia al pasto per oggi.\n", getpid());
}

void check_componenti_gruppo(int sem_id, MemoriaCondivisa *mem, int id_gruppo)
{
    sem_wait(sem_id, SEM_MUTEX_SHM);
    mem->arrivati_in_cassa[id_gruppo]++;

    if (mem->componenti_gruppo[id_gruppo] > mem->arrivati_in_cassa[id_gruppo])
    {
        // Non sono l'ultimo, metto in attesa il semaforo del gruppo in attesa dell'ultimo componente
        sem_signal(sem_id, SEM_MUTEX_SHM);
        sem_wait(sem_id, SEM_GRUPPI_START + id_gruppo);
    }
    else
    {
        sem_signal(sem_id, SEM_MUTEX_SHM);

        // Sono l'ulitmo, libero tutti i componenti del gruppo (tranne me pk non mi sono mai messo in wait)
        for (int i = 0; i < mem->componenti_gruppo[id_gruppo] - 1; i++)
        {
            sem_signal(sem_id, SEM_GRUPPI_START + id_gruppo);
        }
    }
}

void pagamento(int msg_id, int vuole_primo, int vuole_secondo, int vuole_caffe, int id_gruppo, int tipo_ticket, int sem_id, int piatti_presi, MemoriaCondivisa* mem)
{
    sem_wait(sem_id, SEM_STAZ_CASSA);
    printf("[UTENTE %d] È in cassa a pagare per %d piatti...\n", getpid(), piatti_presi);

    // Implementazione comunucazione con operatore cassa tramite coda di messaggi
    MsgCassa msg_da_inviare;
    msg_da_inviare.mtype = MSGQUEUE_REQUEST_TYPE;
    msg_da_inviare.pid_utente = getpid();
    msg_da_inviare.num_primi = vuole_primo;
    msg_da_inviare.num_secondi = vuole_secondo;
    msg_da_inviare.num_coffee = vuole_caffe;
    msg_da_inviare.id_gruppo = id_gruppo;
    msg_da_inviare.tipo_ticket = tipo_ticket;
    msgqueue_send(msg_id, &msg_da_inviare, MSGCASSA_DATA_SIZE);

    // In attesa della ricevuta
    //MsgCassa ricevuta;
    //msgqueue_recv(msg_id, &ricevuta, MSGCASSA_DATA_SIZE, msg_da_inviare.pid_utente);   /*!!!!!!!!!!!!!!!!!!!!!!*/

    // --- INIZIO ATTESA NON BLOCCANTE ---
    MsgCassa ricevuta;
    int scontrino_ricevuto = 0;

    while (mem->mensa_aperta) {
        if (msgrcv(msg_id, &ricevuta, MSGCASSA_DATA_SIZE, getpid(), IPC_NOWAIT) != -1) {
            scontrino_ricevuto = 1;
            break;
        }
        usleep(50000);
    }

    if (!scontrino_ricevuto && msgrcv(msg_id, &ricevuta, MSGCASSA_DATA_SIZE, getpid(), IPC_NOWAIT) != -1) {
        scontrino_ricevuto = 1;
    }

    if (!scontrino_ricevuto) {
        while(msgrcv(msg_id, &ricevuta, MSGCASSA_DATA_SIZE, getpid(), IPC_NOWAIT) != -1);
        printf("[UTENTE %d] La mensa ha chiuso prima di ricevere lo scontrino!\n", getpid());
    }
    // --- FINE ATTESA NON BLOCCANTE ---

    usleep(100000); // Simuliamo il pagamento
    sem_signal(sem_id, SEM_STAZ_CASSA);
}

void consumazione(int sem_id, int *piatti_presi, MemoriaCondivisa* mem)
{
    sem_wait(sem_id, SEM_TAVOLI); // Occupa 1 posto a sedere
    printf("[UTENTE %d] Si è seduto a mangiare!\n", getpid());

    sem_wait(sem_id, SEM_MUTEX_SHM);
    mem->utenti_in_coda--;
    sem_signal(sem_id, SEM_MUTEX_SHM);

    // Mangia per un tempo proporzionale ai piatti (100ms a piatto in questa simulazione)
    usleep((unsigned int)(100000 * (*piatti_presi)));

    printf("[UTENTE %d] Ha finito. Libera il tavolo e va via.\n", getpid());
    sem_signal(sem_id, SEM_TAVOLI); // Libera il posto a sedere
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