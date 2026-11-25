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
    // printf("[OPERATORE %d] Inizializzazione completata (Indice: %d). Segnalazione al responsabile.\n", getpid(), indice);
    sem_signal(sem_id, SEM_SYNC);

    int contato_attivo_sim = 0;

    while (mem->sim_attiva)
    {
        sem_wait(sem_id, SEM_INIZIO_GIORNO);

        // controllo se la simulazione è terminata mentre il processo era bloccato
        if (!mem->sim_attiva)
            break;

        int mio_ruolo = mem->ruolo_operatore[indice];
        int ruolo_effettivo = mio_ruolo;
        int contato_attivo = 0;
        int is_sostituto = (mio_ruolo == RUOLO_NON_ASSEGNATO);
        int counter_pause = 0;

        if (!is_sostituto)
        {
            sem_wait(sem_id, SEM_MUTEX_SHM);
            mem->statistiche_day.num_operatori_attivi++;
            if (!contato_attivo_sim)
            {
                mem->operatori_attivi_sim++;
                contato_attivo_sim = 1;
            }
            sem_signal(sem_id, SEM_MUTEX_SHM);
            contato_attivo = 1;
        }

        while (mem->mensa_aperta)
        {
            if (is_sostituto)
            {
                // controllo se posso sostituire qualcuno che va in pausa
                sem_wait(sem_id, SEM_MUTEX_SHM);
                for (int i = 1; i <= NUM_STAZIONI; i++)
                {
                    if (mem->operatore_in_pausa_ruolo[i] > mem->rientri_in_attesa[i])
                    {
                        mem->operatore_in_pausa_ruolo[i]--;
                        mem->operatori_attivi[i]++;
                        ruolo_effettivo = i;

                        if(!contato_attivo)
                        {
                            mem->statistiche_day.num_operatori_attivi++;
                            contato_attivo = 1;
                        }
                        if (!contato_attivo_sim)
                        {
                            mem->operatori_attivi_sim++;
                            contato_attivo_sim = 1;
                        }

                        break;
                    }
                }
                sem_signal(sem_id, SEM_MUTEX_SHM);
            }

            switch (ruolo_effettivo)
            {
            case RUOLO_PRIMI:
                // printf("[OPERATORE %d] Assegnato alla stazione PRIMI. Giorno %d.\n", getpid(), mem->giorno_in_corso);
                gestisci_stazione(msg_id, sem_id, mem, ruolo_effettivo, &counter_pause, is_sostituto);
                break;

            case RUOLO_SECONDI:
                // printf("[OPERATORE %d] Assegnato alla stazione SECONDI. Giorno %d.\n", getpid(), mem->giorno_in_corso);
                gestisci_stazione(msg_id, sem_id, mem, ruolo_effettivo, &counter_pause, is_sostituto);
                break;

            case RUOLO_COFFEE:
                // printf("[OPERATORE %d] Assegnato alla stazione CAFFE'. Giorno %d.\n", getpid(), mem->giorno_in_corso);
                gestisci_stazione(msg_id, sem_id, mem, ruolo_effettivo, &counter_pause, is_sostituto);
                break;

            case RUOLO_CASSA:
                // printf("[OPERATORE %d] Assegnato alla CASSA. Giorno %d.\n", getpid(), mem->giorno_in_corso);
                gestisci_cassa(msg_id, sem_id, mem, ruolo_effettivo, &counter_pause, is_sostituto);
                break;

            case RUOLO_NON_ASSEGNATO:
                // printf("[OPERATORE %d] Nessun ruolo assegnato. In pausa per il giorno %d.\n", getpid(), mem->giorno_in_corso);
                // aspetto un po' prima di ricontrollare se c'è qualcuno in pausa
                usleep(10000);
                break;

            default:
                break;
            }

            // l'idea è che i sostituti sostituiscano soltanto per la durata della pausa,
            // quindi nell'arco di una giornata di lavoro faranno più mansioni
            if (is_sostituto && ruolo_effettivo != RUOLO_NON_ASSEGNATO)
            {
                // rilasciamo il ruolo temporaneo per essere riassegnati
                ruolo_effettivo = RUOLO_NON_ASSEGNATO;
            }
        }
        sem_signal(sem_id, SEM_GIORNO_CONCLUSO); // giorno finiti
        sem_wait(sem_id, SEM_FINE_GIORNO);       // si aspetta che inizi domani
    }

    // printf("[OPERATORE %d] Terminazione processo.\n", getpid());
    shmdt(mem);
    return EXIT_SUCCESS;
}