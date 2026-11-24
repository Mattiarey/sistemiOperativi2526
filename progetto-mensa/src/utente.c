#include "../include/supportUtente.h"

int main(int argc, char *argv[])
{
    if (argc < 5)
    {
        fprintf(stderr, "Uso: %s <shm_id> <sem_id> <msg_id> <indiceSpawn>\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    int shm_id = atoi(argv[1]);
    int sem_id = atoi(argv[2]);
    int msg_id = atoi(argv[3]);
    int indiceSpawn = atoi(argv[4]);

    MemoriaCondivisa *mem = (MemoriaCondivisa *)shmat(shm_id, NULL, 0);
    if (mem == (void *)-1)
    {
        ErrExit("[UTENTE] errore attch della memoria condivisa");
    }

    // inizializzazione seed per il random value
    srand((unsigned int)getpid() ^ (unsigned int)time(NULL));
    // printf("[UTENTE %d] Entrato in mensa.\n", getpid());
    sem_signal(sem_id, SEM_SYNC);

    while (mem->sim_attiva)
    {
        sem_wait(sem_id, SEM_INIZIO_GIORNO);
        // MENSA APERTA

        // esce se la simulazione è terminata durante il ciclo
        if (!mem->sim_attiva)
            break;

        // printf("[UTENTE %d] Iniziato il giorno %d.\n", getpid(), mem->giorno_in_corso);

        int tipo_ticket = assegna_ticket();

        // inizio attesa
        struct timespec inizio_attesa, fine_attesa;
        clock_gettime(CLOCK_MONOTONIC, &inizio_attesa);

        // scelta del menu
        int vuole_primo = 1, scelta_primo = rand() % mem->menu_mensa.num_primi;
        int vuole_secondo = 1, scelta_secondo = rand() % mem->menu_mensa.num_secondi;
        int vuole_dolce_caffe = rand() % 2;
        int scelta_DC = 0;
        if (vuole_dolce_caffe)
        {
            scelta_DC = rand() % mem->menu_mensa.num_dolci;
        }

        int ha_preso_primo = 0;
        int ha_preso_secondo = 0;
        int ha_preso_caffe = 0;

        int piatti_presi = 0;
        int ha_rinunciato = 0;

        if (vuole_primo)
        {
            int esito_primo = prendi_piatto(sem_id, msg_id, SEM_STAZ_PRIMI, &piatti_presi, scelta_primo, mem);
            if (esito_primo == CHIUSURA_MENSA)
            {
                ha_rinunciato = 1;
            }
            else if (esito_primo == EROGAZIONE_AVVENUTA)
            {
                ha_preso_primo = 1;
            }
            else if (esito_primo == SCORTE_ESAURITE)
            {
                // printf("[UTENTE %d] Piatto %d terminato, cercando alternativa. \n", getpid(), scelta_primo);

                for (int i = 1; i < mem->menu_mensa.num_primi; i++)
                {
                    int prossima_scelta = (scelta_primo + i) % mem->menu_mensa.num_primi;

                    int esito_alt = prendi_piatto(sem_id, msg_id, SEM_STAZ_PRIMI, &piatti_presi, prossima_scelta, mem);
                    
                    if (esito_alt == CHIUSURA_MENSA)
                    {
                        ha_rinunciato = 1;
                        break;
                    }
                    if (esito_alt == EROGAZIONE_AVVENUTA)
                    {
                        ha_preso_primo = 1;
                        break;
                    }
                }

                // if(vuole_primo == SCORTE_ESAURITE)
                // printf("[UTENTE %d] Tutti i primi terminati, si passa ai secondi. \n", getpid());
            }
        }
        /*if (ha_rinunciato || vuole_primo == CHIUSURA_MENSA || vuole_primo == SCORTE_ESAURITE)
            vuole_primo = 0;*/

        if (!ha_rinunciato && vuole_secondo)
        {
            int esito_secondo = prendi_piatto(sem_id, msg_id, SEM_STAZ_SECONDI, &piatti_presi, scelta_secondo, mem);

            if (esito_secondo == CHIUSURA_MENSA)
            {
                ha_rinunciato = 1;
            }
            else if (esito_secondo == EROGAZIONE_AVVENUTA)
            {
                ha_preso_secondo = 1;
            }

            else if (esito_secondo == SCORTE_ESAURITE)
            {
                // printf("[UTENTE %d] Piatto %d terminato, cercando alternativa. \n", getpid(), scelta_secondo);
                
                for (int i = 1; i < mem->menu_mensa.num_secondi; i++)
                {
                    int prossima_scelta = (scelta_secondo + i) % mem->menu_mensa.num_secondi;
                    int esito_alt = prendi_piatto(sem_id, msg_id, SEM_STAZ_SECONDI, &piatti_presi, prossima_scelta, mem);

                    if (esito_alt == CHIUSURA_MENSA)
                    {
                        ha_rinunciato = 1;
                        break;
                    }
                    if (esito_alt == EROGAZIONE_AVVENUTA)
                    {
                        ha_preso_secondo = 1;
                        break;
                    }
                }
                // if(vuole_secondo == SCORTE_ESAURITE)
                // printf("[UTENTE %d] Tutti i secondi terminati, si passa al dolce/caffè. \n", getpid());
            }
        }
        /*if (ha_rinunciato || vuole_secondo == CHIUSURA_MENSA || vuole_secondo == SCORTE_ESAURITE)
            vuole_secondo = 0;*/

        if (!ha_rinunciato && vuole_dolce_caffe && (ha_preso_primo || ha_preso_secondo))
        {
            int esito_caffe = prendi_caffe(sem_id, msg_id, &piatti_presi, mem->menu_mensa.dolci[scelta_DC], mem);

            if (esito_caffe == CHIUSURA_MENSA)
            {
                ha_rinunciato = 1;
            }
            else if (esito_caffe == EROGAZIONE_AVVENUTA)
            {
                ha_preso_caffe = 1;
            }
        }
        /*if (ha_rinunciato || vuole_dolce_caffe == CHIUSURA_MENSA || vuole_dolce_caffe == SCORTE_ESAURITE)
            vuole_dolce_caffe = 0;*/

        if (!ha_rinunciato && piatti_presi > 0)
        {
            MsgCassa richiesta_cassa = {0};
            richiesta_cassa.num_primi = ha_preso_primo;
            richiesta_cassa.num_secondi = ha_preso_secondo;
            richiesta_cassa.num_coffee = ha_preso_caffe;
            richiesta_cassa.id_gruppo = indiceSpawn;
            richiesta_cassa.tipo_ticket = tipo_ticket;


            if (check_componenti_gruppo(sem_id, mem, indiceSpawn) == CHIUSURA_MENSA)
            {
                ha_rinunciato = 1;
            }
            else if (pagamento(msg_id, sem_id, &richiesta_cassa, mem) == CHIUSURA_MENSA)
            {
                ha_rinunciato = 1;
            }
            /*else if (consumazione(sem_id, &piatti_presi, mem) == CHIUSURA_MENSA)
            {
                ha_rinunciato = 1;
            }*/
        }

        float tempo_trascorso = 0.0f;
        clock_gettime(CLOCK_MONOTONIC, &fine_attesa);
        tempo_trascorso = (float)(fine_attesa.tv_sec - inizio_attesa.tv_sec) +
                          (float)(fine_attesa.tv_nsec - inizio_attesa.tv_nsec) / 1e9f;

        if (ha_rinunciato)
        {
            // printf("[UTENTE %d] La mensa ha chiuso mentre ero in attesa. Abbandono.\n", getpid());

            sem_wait(sem_id, SEM_MUTEX_SHM);
            mem->statistiche_day.utenti_non_serviti++;
            mem->statistiche_day.utenti_rinunciatari_coda++;
            mem->statistiche_day.tot_primo += (unsigned int)ha_preso_primo;
            mem->statistiche_day.tot_secondo_contorno += (unsigned int)ha_preso_secondo;
            mem->statistiche_day.tot_dolce_caffe += (unsigned int)ha_preso_caffe;
            mem->statistiche_day.tempo_attesa_totale += tempo_trascorso;
            sem_signal(sem_id, SEM_MUTEX_SHM);
        }
        else if (piatti_presi == 0)
        {
            fine_scorte(sem_id, indiceSpawn, mem);

            sem_wait(sem_id, SEM_MUTEX_SHM);
            mem->statistiche_day.tempo_attesa_totale += tempo_trascorso;
            sem_signal(sem_id, SEM_MUTEX_SHM);
        }
        else
        {
            consumazione(sem_id, &piatti_presi, mem);
            // printf("[DEBUG STATS PRIMO UTENTE %d] vuole_primo: %d, ha_preso_primo: %d \n", getpid(), vuole_primo, ha_preso_primo);
            // printf("[DEBUG STATS SECONDO UTENTE %d] vuole_secondo: %d, ha_preso_secondo: %d \n", getpid(), vuole_secondo, ha_preso_secondo);

            // l'utente ha completato l'intero percorso con successo
            sem_wait(sem_id, SEM_MUTEX_SHM);
            mem->statistiche_day.utenti_serviti++;
            mem->statistiche_day.tot_primo += (unsigned int)ha_preso_primo;
            mem->statistiche_day.tot_secondo_contorno += (unsigned int)ha_preso_secondo;
            mem->statistiche_day.tot_dolce_caffe += (unsigned int)ha_preso_caffe;
            mem->statistiche_day.tempo_attesa_totale += tempo_trascorso;
            sem_signal(sem_id, SEM_MUTEX_SHM);
        }

        // printf("[UTENTE %d] Giorno %d terminato", getpid(), mem->giorno_in_corso);
        sem_signal(sem_id, SEM_GIORNO_CONCLUSO);
        sem_wait(sem_id, SEM_FINE_GIORNO);
    }
    // printf("[UTENTE %d] Simulazione terminata, detach memoria condivisa e terminazione", getpid());
    shmdt(mem);
    return EXIT_SUCCESS;
}
