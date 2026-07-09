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

        int counter_pause_fatte = 0;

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
                printf("[OPERATORE %d] Assegnato alla stazione PRIMI. Giorno %d.\n", getpid(), mem->giorno_in_corso);

                //sem_wait(sem_id, SEM_STAZ_PRIMI);
                while (mem->mensa_aperta)
                {
                    MsgStazioni msg;

                    if(msgrcv(msg_id, &msg, MSGSTAZIONI_DATA_SIZE, MSGQUEUE_PRIMI_TYPE, IPC_NOWAIT) != -1)
                    {
                        unsigned int tempo = calcola_tempo_servizio(mem->avg_srvc_primi, 50, mem);
                        usleep(tempo);
                        msg.mtype = msg.pid_utente;
                        msgqueue_send(msg_id, &msg, MSGSTAZIONI_DATA_SIZE);
                        printf("[OPERATORE %d] Piatto di PRIMI servito all'utente %d. (Giorno %d)\n", getpid(), msg.pid_utente, mem->giorno_in_corso);
                    }
                    else
                    {
                        int in_pausa = 0;

                        // Per controllare se si può fare la pausa
                        sem_wait(sem_id, SEM_MUTEX_SHM);

                        if (counter_pause_fatte < mem->max_pause && mem->operatori_attivi[mio_ruolo] > 1)
                        {
                            // Si può fare la pausa
                            mem->operatori_attivi[mio_ruolo]--;
                            mem->statistiche_day.tot_pause++;
                            counter_pause_fatte++;
                            in_pausa = 1;
                            printf("[OPERATORE %d] Vado in pausa! (Pausa %d di %d). Colleghi rimasti: %d\n", getpid(), counter_pause_fatte, mem->max_pause, mem->operatori_attivi[mio_ruolo]);
                        }

                        sem_signal(sem_id, SEM_MUTEX_SHM); 

                        if (in_pausa)
                        {
                            // Simulazione pausa
                            usleep(500000);

                            // Rientro dalla pausa
                            sem_wait(sem_id, SEM_MUTEX_SHM);
                            mem->operatori_attivi[mio_ruolo]++;
                            sem_signal(sem_id, SEM_MUTEX_SHM);

                            printf("[OPERATORE %d] Fine pausa. Torno al bancone. Colleghi attivi: %d\n", getpid(), mem->operatori_attivi[mio_ruolo]);
                        }
                        else
                        {
                            // No pausa
                            usleep(1000);
                        }
                    }
                }
                //sem_signal(sem_id, SEM_STAZ_PRIMI);
                break;
                
            case RUOLO_SECONDI:
                printf("[OPERATORE %d] Assegnato alla stazione SECONDI. Giorno %d.\n", getpid(), mem->giorno_in_corso);
                
                //sem_wait(sem_id, SEM_STAZ_SECONDI);
                while (mem->mensa_aperta)
                {
                    MsgStazioni msg;

                    if(msgrcv(msg_id, &msg, MSGSTAZIONI_DATA_SIZE, MSGQUEUE_SECONDI_TYPE, IPC_NOWAIT) != -1)
                    {
                        unsigned int tempo = calcola_tempo_servizio(mem->avg_srvc_secondi, 50, mem);
                        usleep(tempo);
                        msg.mtype = msg.pid_utente;
                        msgqueue_send(msg_id, &msg, MSGSTAZIONI_DATA_SIZE);
                        printf("[OPERATORE %d] Piatto di SECONDI servito all'utente %d. (Giorno %d)\n", getpid(), msg.pid_utente, mem->giorno_in_corso);
                    }
                    else
                    {
                        int in_pausa = 0;

                        // Per controllare se si può fare la pausa
                        sem_wait(sem_id, SEM_MUTEX_SHM);

                        if (counter_pause_fatte < mem->max_pause && mem->operatori_attivi[mio_ruolo] > 1)
                        {
                            // Si può fare la pausa
                            mem->operatori_attivi[mio_ruolo]--;
                            mem->statistiche_day.tot_pause++;
                            counter_pause_fatte++;
                            in_pausa = 1;
                            printf("[OPERATORE %d] Vado in pausa! (Pausa %d di %d). Colleghi rimasti: %d\n", getpid(), counter_pause_fatte, mem->max_pause, mem->operatori_attivi[mio_ruolo]);
                        }

                        sem_signal(sem_id, SEM_MUTEX_SHM); 

                        if (in_pausa)
                        {
                            // Simulazione pausa
                            usleep(500000);

                            // Rientro dalla pausa
                            sem_wait(sem_id, SEM_MUTEX_SHM);
                            mem->operatori_attivi[mio_ruolo]++;
                            sem_signal(sem_id, SEM_MUTEX_SHM);

                            printf("[OPERATORE %d] Fine pausa. Torno al bancone. Colleghi attivi: %d\n", getpid(), mem->operatori_attivi[mio_ruolo]);
                        }
                        else
                        {
                            // No pausa
                            usleep(1000);
                        }
                    }
                }
                //sem_signal(sem_id, SEM_STAZ_SECONDI);
                break;
                
            case RUOLO_COFFEE:
                printf("[OPERATORE %d] Assegnato alla stazione CAFFE'. Giorno %d.\n", getpid(), mem->giorno_in_corso);

                //sem_wait(sem_id, SEM_STAZ_CAFFE);
                while (mem->mensa_aperta)
                {
                    MsgStazioni msg;

                    if(msgrcv(msg_id, &msg, MSGSTAZIONI_DATA_SIZE, MSGQUEUE_CAFFE_TYPE, IPC_NOWAIT) != -1)
                    {
                        unsigned int tempo = calcola_tempo_servizio(mem->avg_srvc_coffee, 50, mem);
                        usleep(tempo);
                        msg.mtype = msg.pid_utente;
                        msgqueue_send(msg_id, &msg, MSGSTAZIONI_DATA_SIZE);
                        printf("[OPERATORE %d] CAFFE' servito all'utente %d. (Giorno %d)\n", getpid(), msg.pid_utente, mem->giorno_in_corso);
                    }
                    else
                    {
                        int in_pausa = 0;

                        // Per controllare se si può fare la pausa
                        sem_wait(sem_id, SEM_MUTEX_SHM);

                        if (counter_pause_fatte < mem->max_pause && mem->operatori_attivi[mio_ruolo] > 1)
                        {
                            // Si può fare la pausa
                            mem->operatori_attivi[mio_ruolo]--;
                            mem->statistiche_day.tot_pause++;
                            counter_pause_fatte++;
                            in_pausa = 1;
                            printf("[OPERATORE %d] Vado in pausa! (Pausa %d di %d). Colleghi rimasti: %d\n", getpid(), counter_pause_fatte, mem->max_pause, mem->operatori_attivi[mio_ruolo]);
                        }

                        sem_signal(sem_id, SEM_MUTEX_SHM); 

                        if (in_pausa)
                        {
                            // Simulazione pausa
                            usleep(500000);

                            // Rientro dalla pausa
                            sem_wait(sem_id, SEM_MUTEX_SHM);
                            mem->operatori_attivi[mio_ruolo]++;
                            sem_signal(sem_id, SEM_MUTEX_SHM);

                            printf("[OPERATORE %d] Fine pausa. Torno al bancone. Colleghi attivi: %d\n", getpid(), mem->operatori_attivi[mio_ruolo]);
                        }
                        else
                        {
                            // No pausa
                            usleep(1000);
                        }
                    }
                }
                //sem_signal(sem_id, SEM_STAZ_CAFFE);
                break;
                
            case RUOLO_CASSA:
                printf("[OPERATORE %d] Assegnato alla CASSA. Giorno %d.\n", getpid(), mem->giorno_in_corso);

                int check = 0;
                
                // Il cassiere lavora finché la mensa è aperta
                while (mem->mensa_aperta)
                {
                    if(mem->casse_bloccate)
                    {
                        if(!check)
                        {
                            printf("[CASSIERE %d] ⚠️ GUASTO: Sistema bloccato, impossibile emettere scontrini...\n", getpid());
                            check = 1;
                        }
                        usleep(50000);
                        continue;
                    }
                    else if(check)
                    {
                        printf("[CASSIERE %d] RIPRISTINO: Torno operativo!\n", getpid());
                        check = 0;
                    }
                    MsgCassa msg;
                    // Ricezione non bloccante, IPC_NOWAIT
                    if (msgrcv(msg_id, &msg, MSGCASSA_DATA_SIZE, MSGQUEUE_REQUEST_TYPE, IPC_NOWAIT) != -1)
                    {
                        unsigned int tempo = calcola_tempo_servizio(mem->avg_srvc_cassa, 50, mem);
                        usleep(tempo);

                        float totale = ((float)msg.num_primi * mem->price_primi) +  ((float)msg.num_secondi * mem->price_secondi) + ((float)msg.num_coffee * mem->price_coffee);

                        // Creazione ricevuta
                        MsgCassa ricevuta;
                        ricevuta.mtype = msg.pid_utente; // mtype = pid_utente
                        ricevuta.totale = totale;

                        msgqueue_send(msg_id, &ricevuta, MSGCASSA_DATA_SIZE);

                        // Aggiornamento ricavo giornaliero
                        sem_wait(sem_id, SEM_MUTEX_SHM);
                        mem->statistiche_day.ricavo += totale;
                        sem_signal(sem_id, SEM_MUTEX_SHM);

                        printf("[CASSIERE %d] Scontrino di %.2f € emesso per l'utente %d\n", getpid(), totale, msg.pid_utente);
                    }
                    else
                    {
                        int in_pausa = 0;

                        // Per controllare se si può fare la pausa
                        sem_wait(sem_id, SEM_MUTEX_SHM);

                        if (counter_pause_fatte < mem->max_pause && mem->operatori_attivi[mio_ruolo] > 1)
                        {
                            // Si può fare la pausa
                            mem->operatori_attivi[mio_ruolo]--;
                            mem->statistiche_day.tot_pause++;
                            counter_pause_fatte++;
                            in_pausa = 1;
                            printf("[OPERATORE %d] Vado in pausa! (Pausa %d di %d). Colleghi rimasti: %d\n", getpid(), counter_pause_fatte, mem->max_pause, mem->operatori_attivi[mio_ruolo]);
                        }

                        sem_signal(sem_id, SEM_MUTEX_SHM); 

                        if (in_pausa)
                        {
                            // Simulazione pausa
                            usleep(500000);

                            // Rientro dalla pausa
                            sem_wait(sem_id, SEM_MUTEX_SHM);
                            mem->operatori_attivi[mio_ruolo]++;
                            sem_signal(sem_id, SEM_MUTEX_SHM);

                            printf("[OPERATORE %d] Fine pausa. Torno al bancone. Colleghi attivi: %d\n", getpid(), mem->operatori_attivi[mio_ruolo]);
                        }
                        else
                        {
                            // No pausa
                            usleep(1000);
                        }
                    }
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