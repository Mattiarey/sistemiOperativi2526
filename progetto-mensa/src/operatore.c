#include "../include/supportOperatore.h"


int main(int argc, char *argv[])
{
    if (argc < 5)
    {
        fprintf(stderr, "Uso: %s <shm_id> <sem_id> <msg_id> <indice>\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    int shm_id = atoi(argv[1]);
    int sem_id = atoi(argv[2]);
    int msg_id = atoi(argv[3]);
    int indice = atoi(argv[4]);

    // attach
    MemoriaCondivisa *mem = (MemoriaCondivisa *)shmat(shm_id, NULL, 0);
    if (mem == (void *)-1)
    {
        ErrExit("[OPERATORE] Errore shmat"); // non posso mettere il pid qui, al massimo se serve si cambia
    }

    srand((unsigned int)(getpid() ^ time(NULL)));

    // DEBUG, poi togliere
    //printf("[OPERATORE %d] Inizializzazione completata (Indice: %d). Segnalazione al responsabile.\n", getpid(), indice);
    sem_signal(sem_id, SEM_SYNC);

    while (mem->sim_attiva)
    {
        sem_wait(sem_id, SEM_INIZIO_GIORNO);

        // controllo se la simulazione è terminata mentre il processo era bloccato
        if (!mem->sim_attiva)
            break;

        int mio_ruolo = mem->ruolo_operatore[indice];

        if (mio_ruolo != RUOLO_NON_ASSEGNATO)
        {
            sem_wait(sem_id, SEM_MUTEX_SHM);
            mem->statistiche_day.num_operatori_attivi++;
            sem_signal(sem_id, SEM_MUTEX_SHM);
        }

        switch (mio_ruolo)
        {
            case RUOLO_PRIMI:
                //printf("[OPERATORE %d] Assegnato alla stazione PRIMI. Giorno %d.\n", getpid(), mem->giorno_in_corso);
                gestisci_stazione(msg_id, sem_id, mem, mio_ruolo, MSGQUEUE_PRIMI_TYPE, mem->avg_srvc_primi);
                break;
                
            case RUOLO_SECONDI:
                //printf("[OPERATORE %d] Assegnato alla stazione SECONDI. Giorno %d.\n", getpid(), mem->giorno_in_corso);
                gestisci_stazione(msg_id, sem_id, mem, mio_ruolo, MSGQUEUE_SECONDI_TYPE, mem->avg_srvc_secondi);
                break;
                
            case RUOLO_COFFEE:
                //printf("[OPERATORE %d] Assegnato alla stazione CAFFE'. Giorno %d.\n", getpid(), mem->giorno_in_corso);
                gestisci_stazione(msg_id, sem_id, mem, mio_ruolo, MSGQUEUE_CAFFE_TYPE, mem->avg_srvc_coffee);
                break;
                
            case RUOLO_CASSA:
                //printf("[OPERATORE %d] Assegnato alla CASSA. Giorno %d.\n", getpid(), mem->giorno_in_corso);
                gestisci_cassa(msg_id, sem_id, mem, mio_ruolo);
                break;
                
            case RUOLO_NON_ASSEGNATO:
                //printf("[OPERATORE %d] Nessun ruolo assegnato. In pausa per il giorno %d.\n", getpid(), mem->giorno_in_corso);
                break;
                
            default:
                break;
        }
        sem_signal(sem_id, SEM_GIORNO_CONCLUSO); // giorno finiti
        sem_wait(sem_id, SEM_FINE_GIORNO); // si aspetta che inizi domani
    }

    //printf("[OPERATORE %d] Terminazione processo.\n", getpid());
    shmdt(mem);
    return EXIT_SUCCESS;
}