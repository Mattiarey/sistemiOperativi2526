#include "../include/operatore.h"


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
    printf("[OPERATORE %d] Inizializzazione completata (Indice: %d). Segnalazione al responsabile.\n", getpid(), indice);
    sem_signal(sem_id, SEM_SYNC);

    while (mem->sim_attiva)
    {
        sem_wait(sem_id, SEM_INIZIO_GIORNO);

        // controllo se la simulazione è terminata mentre il processo era bloccato
        if (!mem->sim_attiva)
            break;

        int mio_ruolo = mem->ruolo_operatore[indice];

        switch (mio_ruolo)
        {
            case RUOLO_PRIMI:
                printf("[OPERATORE %d] Assegnato alla stazione PRIMI. Giorno %d.\n", getpid(), mem->giorno_in_corso);
                break;
                
            case RUOLO_SECONDI:
                printf("[OPERATORE %d] Assegnato alla stazione SECONDI. Giorno %d.\n", getpid(), mem->giorno_in_corso);
                break;
                
            case RUOLO_COFFEE:
                printf("[OPERATORE %d] Assegnato alla stazione CAFFE'. Giorno %d.\n", getpid(), mem->giorno_in_corso);
                break;
                
            case RUOLO_CASSA:
                printf("[OPERATORE %d] Assegnato alla CASSA. Giorno %d.\n", getpid(), mem->giorno_in_corso);
                
                // Il cassiere lavora finché la mensa è aperta
                while (mem->mensa_aperta)
                {
                    MsgCassa msg;
                    // Ricezione non bloccante, IPC_NOWAIT
                    if (msgrcv(msg_id, &msg, MSGQUEUE_DATA_SIZE, MSGQUEUE_REQUEST_TYPE, IPC_NOWAIT) != -1)
                    {
                        float totale = ((float)msg.num_primi * mem->price_primi) +  ((float)msg.num_secondi * mem->price_secondi) + ((float)msg.num_coffee * mem->price_coffee);

                        // Creazione ricevuta
                        MsgCassa ricevuta;
                        ricevuta.mtype = msg.pid_utente; // mtype = pid_utente
                        ricevuta.totale = totale;

                        msgqueue_send(msg_id, &ricevuta);

                        // Aggiornamento ricavo giornaliero
                        sem_wait(sem_id, SEM_MUTEX_SHM);
                        mem->statistiche_day.ricavo += totale;
                        sem_signal(sem_id, SEM_MUTEX_SHM);

                        printf("[CASSIERE %d] Scontrino di %.2f € emesso per l'utente %d\n", getpid(), totale, msg.pid_utente);
                    }
                    else
                        usleep(50000);
                }
                printf("[CASSIERE %d] Fine turno cassa per il giorno %d.\n", getpid(), mem->giorno_in_corso);
                break;
                
            case RUOLO_NON_ASSEGNATO:
                printf("[OPERATORE %d] Nessun ruolo assegnato. In pausa per il giorno %d.\n", getpid(), mem->giorno_in_corso);
                break;
                
            default:
                break;
        }
        sem_signal(sem_id, SEM_GIORNO_CONCLUSO); // giorno finiti
        sem_wait(sem_id, SEM_FINE_GIORNO); // si aspetta che inizi domani
        // Nella versione definitiva, qui dovrà essere implementato un ciclo per 
        // servire le richieste concorrenti degli utenti ed effettuare le pause
        // fino al termine della giornata lavorativa.
    }

    printf("[OPERATORE %d] Terminazione processo.\n", getpid());
    shmdt(mem);
    return EXIT_SUCCESS;
}