#include "../include/supportOperatore.h"

#define DURATA_PAUSA_MIN 15    // durata pausa in minuti virtuali (scalata su N_NANO_SECS)
#define PROB_PAUSA_PERCENT 15  // probabilità di pausa al termine del servizio

static void invia_risposta(int msg_id, const void *msg, size_t data_size,
                           MemoriaCondivisa *mem)
{
    while (mem->mensa_aperta &&
           !msgqueue_send_nonblocking(msg_id, msg, data_size)) {
        usleep(1000);
    }
}

static void attendi_pausa(MemoriaCondivisa *mem)
{
    long long durata_tot_ns = (long long)DURATA_PAUSA_MIN * mem->n_nano_secs;
    long long trascorso_ns = 0;
    const long long step_ns = 10000000LL; // 10 ms per reagire alla chiusura mensa

    while (mem->mensa_aperta && trascorso_ns < durata_tot_ns) {
        long long residuo = durata_tot_ns - trascorso_ns;
        long long attesa = (residuo < step_ns) ? residuo : step_ns;

        struct timespec ts, rem;
        ts.tv_sec = (time_t)(attesa / 1000000000LL);
        ts.tv_nsec = (long)(attesa % 1000000000LL);

        while (mem->mensa_aperta && nanosleep(&ts, &rem) == -1) {
            if (errno == EINTR) {
                ts = rem;
            } else {
                break;
            }
        }
        trascorso_ns += attesa;
    }
}

static int sostituto_deve_uscire(int sem_id, MemoriaCondivisa *mem, int mio_ruolo)
{
    int esci = 0;

    sem_wait(sem_id, SEM_MUTEX_SHM);
    if (mem->rientri_in_attesa[mio_ruolo] > mem->operatore_in_pausa_ruolo[mio_ruolo]) {
        mem->operatori_attivi[mio_ruolo]--;
        mem->operatore_in_pausa_ruolo[mio_ruolo]++;
        esci = 1;
    }
    sem_signal(sem_id, SEM_MUTEX_SHM);

    return esci;
}

int gestisci_pausa(int sem_id, MemoriaCondivisa *mem, int mio_ruolo, int *counter_pause, int is_sostituto)
{
    if (*counter_pause >= mem->max_pause || (rand() % 100) >= PROB_PAUSA_PERCENT)
        return 0;

    int in_pausa = 0;

    sem_wait(sem_id, SEM_MUTEX_SHM);
    if (*counter_pause < mem->max_pause && mem->operatori_attivi[mio_ruolo] > 1) {
        mem->operatori_attivi[mio_ruolo]--;
        mem->statistiche_day.tot_pause++;
        (*counter_pause)++;
        in_pausa = 1;

        if (mio_ruolo > RUOLO_NON_ASSEGNATO && mio_ruolo <= NUM_STAZIONI) {
            mem->operatore_in_pausa_ruolo[mio_ruolo]++;
        }
    }
    sem_signal(sem_id, SEM_MUTEX_SHM);

    if (!in_pausa) {
        return 0;
    }

    attendi_pausa(mem);

    // Il sostituto ha già liberato il posto: finita la pausa torna disponibile in operatore.c
    if (is_sostituto) {
        return 1;
    }

    // Il titolare riprende il posto (o chiede al sostituto di cederglielo)
    if (!mem->mensa_aperta) {
        return 0;
    }

    int rientrato = 0;
    sem_wait(sem_id, SEM_MUTEX_SHM);
    if (mem->operatore_in_pausa_ruolo[mio_ruolo] > 0) {
        mem->operatore_in_pausa_ruolo[mio_ruolo]--;
        mem->operatori_attivi[mio_ruolo]++;
        rientrato = 1;
    } else {
        mem->rientri_in_attesa[mio_ruolo]++;
    }
    sem_signal(sem_id, SEM_MUTEX_SHM);

    while (!rientrato && mem->mensa_aperta) 
    {
        usleep(1000);
        sem_wait(sem_id, SEM_MUTEX_SHM);
        if (mem->operatore_in_pausa_ruolo[mio_ruolo] > 0) 
        {
            mem->operatore_in_pausa_ruolo[mio_ruolo]--;
            mem->rientri_in_attesa[mio_ruolo]--;
            mem->operatori_attivi[mio_ruolo]++;
            rientrato = 1;
        }
        sem_signal(sem_id, SEM_MUTEX_SHM);
    }

    return 0;
}

void gestisci_stazione(int msg_id, int sem_id, MemoriaCondivisa *mem, int mio_ruolo, int *counter_pause, int is_sostituto)
{
    long mtype_coda = (mio_ruolo == RUOLO_PRIMI) ? MSGQUEUE_PRIMI_TYPE : (mio_ruolo == RUOLO_SECONDI) ? MSGQUEUE_SECONDI_TYPE : MSGQUEUE_CAFFE_TYPE;
    int avg_srvc_time = (mio_ruolo == RUOLO_PRIMI) ? mem->avg_srvc_primi : (mio_ruolo == RUOLO_SECONDI) ? mem->avg_srvc_secondi : mem->avg_srvc_coffee;

    while (mem->mensa_aperta) 
    {
        if (is_sostituto && sostituto_deve_uscire(sem_id, mem, mio_ruolo))
            return;

        MsgStazioni msg;
        if (msgrcv(msg_id, &msg, MSGSTAZIONI_DATA_SIZE, mtype_coda, IPC_NOWAIT) != -1) 
        {
            int perc = (mio_ruolo == RUOLO_COFFEE) ? 80 : 50;
            unsigned int tempo = calcola_tempo_servizio(avg_srvc_time, perc, mem);
            usleep(tempo);

            msg.mtype = msg.pid_utente;
            invia_risposta(msg_id, &msg, MSGSTAZIONI_DATA_SIZE, mem);

            if (gestisci_pausa(sem_id, mem, mio_ruolo, counter_pause, is_sostituto))
                return;
        } else {
            usleep(1000);
        }
    }
}

void gestisci_cassa(int msg_id, int sem_id, MemoriaCondivisa *mem, int mio_ruolo, int *counter_pause, int is_sostituto)
{
    int check_guasto = 0;

    while (mem->mensa_aperta) 
    {
        if (is_sostituto && sostituto_deve_uscire(sem_id, mem, mio_ruolo))
            return;

        if (mem->casse_bloccate) {
            if (!check_guasto) {
                printf("[CASSIERE %d] GUASTO: Sistema bloccato, impossibile emettere scontrini...\n", getpid());
                check_guasto = 1;
            }
            usleep(50000);
            continue;
        } else if (check_guasto) {
            printf("[CASSIERE %d] RIPRISTINO: Torno operativo!\n", getpid());
            check_guasto = 0;
        }

        MsgCassa msg;
        if (msgrcv(msg_id, &msg, MSGCASSA_DATA_SIZE, MSGQUEUE_REQUEST_TYPE, IPC_NOWAIT) != -1) {
            unsigned int tempo = calcola_tempo_servizio(mem->avg_srvc_cassa, 20, mem);
            usleep(tempo);

            float totale = ((float)msg.num_primi * mem->price_primi) + ((float)msg.num_secondi * mem->price_secondi) + ((float)msg.num_coffee * mem->price_coffee);

            if (msg.tipo_ticket == UTENTE_W_TICKET)
                totale = totale * 0.80f;

            MsgCassa ricevuta = {0};
            ricevuta.mtype = msg.pid_utente;
            ricevuta.totale = totale;
            invia_risposta(msg_id, &ricevuta, MSGCASSA_DATA_SIZE, mem);

            sem_wait(sem_id, SEM_MUTEX_SHM);
            mem->statistiche_day.ricavo += totale;
            sem_signal(sem_id, SEM_MUTEX_SHM);

            if (gestisci_pausa(sem_id, mem, mio_ruolo, counter_pause, is_sostituto))
                return;
        } else {
            usleep(1000);
        }
    }
}