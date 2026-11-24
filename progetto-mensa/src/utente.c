#include "../include/supportUtente.h"

static float tempo_trascorso_sec(struct timespec start, struct timespec end)
{
    return (float)(end.tv_sec - start.tv_sec) +
           (float)(end.tv_nsec - start.tv_nsec) / 1e9f;
}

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
        ErrExit("[UTENTE] errore attach della memoria condivisa");
    }

    srand((unsigned int)getpid() ^ (unsigned int)time(NULL));
    sem_signal(sem_id, SEM_SYNC);

    while (mem->sim_attiva)
    {
        sem_wait(sem_id, SEM_INIZIO_GIORNO);

        if (!mem->sim_attiva)
            break;

        int tipo_ticket = assegna_ticket();

        float attesa_stazione[NUM_STAZIONI] = {0.0f};
        unsigned int accessi_stazione[NUM_STAZIONI] = {0};
        struct timespec t_inizio, t_fine;

        // Scelta del menu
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
            accessi_stazione[STAZIONE_PRIMI] = 1;
            clock_gettime(CLOCK_MONOTONIC, &t_inizio);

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
            }

            clock_gettime(CLOCK_MONOTONIC, &t_fine);
            attesa_stazione[STAZIONE_PRIMI] = tempo_trascorso_sec(t_inizio, t_fine);
        }

        if (!ha_rinunciato && vuole_secondo)
        {
            accessi_stazione[STAZIONE_SECONDI] = 1;
            clock_gettime(CLOCK_MONOTONIC, &t_inizio);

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
            }

            clock_gettime(CLOCK_MONOTONIC, &t_fine);
            attesa_stazione[STAZIONE_SECONDI] = tempo_trascorso_sec(t_inizio, t_fine);
        }

        if (!ha_rinunciato && vuole_dolce_caffe && (ha_preso_primo || ha_preso_secondo))
        {
            accessi_stazione[STAZIONE_CAFFE] = 1;
            clock_gettime(CLOCK_MONOTONIC, &t_inizio);

            int esito_caffe = prendi_caffe(sem_id, msg_id, &piatti_presi, mem->menu_mensa.dolci[scelta_DC], mem);
            if (esito_caffe == CHIUSURA_MENSA)
            {
                ha_rinunciato = 1;
            }
            else if (esito_caffe == EROGAZIONE_AVVENUTA)
            {
                ha_preso_caffe = 1;
            }

            clock_gettime(CLOCK_MONOTONIC, &t_fine);
            attesa_stazione[STAZIONE_CAFFE] = tempo_trascorso_sec(t_inizio, t_fine);
        }

        if (!ha_rinunciato && piatti_presi > 0)
        {
            MsgCassa richiesta_cassa = {0};
            richiesta_cassa.num_primi = ha_preso_primo;
            richiesta_cassa.num_secondi = ha_preso_secondo;
            richiesta_cassa.num_coffee = ha_preso_caffe;
            richiesta_cassa.id_gruppo = indiceSpawn;
            richiesta_cassa.tipo_ticket = (TipoUtente)tipo_ticket;

            accessi_stazione[STAZIONE_CASSA] = 1;
            clock_gettime(CLOCK_MONOTONIC, &t_inizio);

            if (check_componenti_gruppo(sem_id, mem, indiceSpawn) == CHIUSURA_MENSA)
            {
                ha_rinunciato = 1;
            }
            else if (pagamento(msg_id, sem_id, &richiesta_cassa, mem) == CHIUSURA_MENSA)
            {
                ha_rinunciato = 1;
            }

            clock_gettime(CLOCK_MONOTONIC, &t_fine);
            attesa_stazione[STAZIONE_CASSA] = tempo_trascorso_sec(t_inizio, t_fine);
        }

        float tempo_trascorso = 0.0f;
        for (int s = 0; s < NUM_STAZIONI; s++)
        {
            tempo_trascorso += attesa_stazione[s];
        }

        if (ha_rinunciato)
        {
            sem_wait(sem_id, SEM_MUTEX_SHM);
            mem->statistiche_day.utenti_non_serviti++;
            mem->statistiche_day.utenti_rinunciatari_coda++;
            mem->statistiche_day.tot_primo += (unsigned int)ha_preso_primo;
            mem->statistiche_day.tot_secondo_contorno += (unsigned int)ha_preso_secondo;
            mem->statistiche_day.tot_dolce_caffe += (unsigned int)ha_preso_caffe;
            mem->statistiche_day.tempo_attesa_totale += tempo_trascorso;
            for (int s = 0; s < NUM_STAZIONI; s++)
            {
                mem->statistiche_day.tempo_attesa_stazione[s] += attesa_stazione[s];
                mem->statistiche_day.utenti_stazione[s] += accessi_stazione[s];
            }
            sem_signal(sem_id, SEM_MUTEX_SHM);
        }
        else if (piatti_presi == 0)
        {
            fine_scorte(sem_id, indiceSpawn, mem);

            sem_wait(sem_id, SEM_MUTEX_SHM);
            mem->statistiche_day.tempo_attesa_totale += tempo_trascorso;
            for (int s = 0; s < NUM_STAZIONI; s++)
            {
                mem->statistiche_day.tempo_attesa_stazione[s] += attesa_stazione[s];
                mem->statistiche_day.utenti_stazione[s] += accessi_stazione[s];
            }
            sem_signal(sem_id, SEM_MUTEX_SHM);
        }
        else
        {
            consumazione(sem_id, &piatti_presi, mem);

            sem_wait(sem_id, SEM_MUTEX_SHM);
            mem->statistiche_day.utenti_serviti++;
            mem->statistiche_day.tot_primo += (unsigned int)ha_preso_primo;
            mem->statistiche_day.tot_secondo_contorno += (unsigned int)ha_preso_secondo;
            mem->statistiche_day.tot_dolce_caffe += (unsigned int)ha_preso_caffe;
            mem->statistiche_day.tempo_attesa_totale += tempo_trascorso;
            for (int s = 0; s < NUM_STAZIONI; s++)
            {
                mem->statistiche_day.tempo_attesa_stazione[s] += attesa_stazione[s];
                mem->statistiche_day.utenti_stazione[s] += accessi_stazione[s];
            }
            sem_signal(sem_id, SEM_MUTEX_SHM);
        }

        sem_signal(sem_id, SEM_GIORNO_CONCLUSO);
        sem_wait(sem_id, SEM_FINE_GIORNO);
    }

    shmdt(mem);
    return EXIT_SUCCESS;
}