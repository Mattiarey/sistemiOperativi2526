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
    printf("[UTENTE %d] Entrato in mensa.\n", getpid());
    sem_signal(sem_id, SEM_SYNC);

    while (mem->sim_attiva)
    {
        sem_wait(sem_id, SEM_INIZIO_GIORNO);
        // ============== MENSA APERTA =====================

        // esce se la simulazione è terminata durante il ciclo
        if (!mem->sim_attiva)
            break;

        printf("[UTENTE %d] Entrato in mensa per il giorno %d.\n", getpid(), mem->giorno_in_corso);

        // Definizione TICKET utente
        int tipo_ticket = assegna_ticket();

        // inizio attesa
        struct timespec inizio_attesa, fine_attesa;
        clock_gettime(CLOCK_MONOTONIC, &inizio_attesa);

        // scelta del menu, per ora così, poi da menu.txt
        int vuole_primo = 1, scelta_primo = rand() % mem->menu_mensa.num_primi;
        int vuole_secondo = 1, scelta_secondo = rand() % mem->menu_mensa.num_secondi;
        int vuole_dolce_caffe = rand() % 2, scelta_DC = rand() % mem->menu_mensa.num_dolci; 

        int piatti_presi = 0;
        int ha_rinunciato = 0;

        if (vuole_primo)
        {
            vuole_primo = prendi_piatto(sem_id, SEM_STAZ_PRIMI, &piatti_presi, mem->porzioni_primi_rimanenti, scelta_primo, mem->menu_mensa.primi[scelta_primo], mem);
            
            if (vuole_primo == CHIUSURA_MENSA) {
                ha_rinunciato = 1;
            }

            else if(vuole_primo == SCORTE_ESAURITE)
            {
                printf("[UTENTE %d] Piatto %d terminato, cerco un'alternativa.. \n", getpid(), scelta_primo);

                for(int i = 1; i < mem->menu_mensa.num_primi; i++)
                {
                    int prossima_scelta = (scelta_primo + i) % mem->menu_mensa.num_primi;
                    
                    vuole_primo = prendi_piatto(sem_id, SEM_STAZ_PRIMI, &piatti_presi, mem->porzioni_primi_rimanenti, prossima_scelta, mem->menu_mensa.primi[prossima_scelta], mem);

                    if (vuole_primo == CHIUSURA_MENSA) {
                        ha_rinunciato = 1;
                        break;
                    }

                    if(vuole_primo == EROGAZIONE_AVVENUTA)  
                        break;
                }

                if(vuole_primo == SCORTE_ESAURITE)
                printf("[UTENTE %d] Tutti i primi sono terminati, passo ai secondi. \n", getpid());
            }
        }
        if (ha_rinunciato || vuole_primo == CHIUSURA_MENSA || vuole_primo == SCORTE_ESAURITE) vuole_primo = 0;
        

        if (!ha_rinunciato && vuole_secondo)
        {
            vuole_secondo = prendi_piatto(sem_id, SEM_STAZ_SECONDI, &piatti_presi, mem->porzioni_secondi_rimanenti, scelta_secondo, mem->menu_mensa.secondi[scelta_secondo], mem);

            if (vuole_secondo == CHIUSURA_MENSA) {
                ha_rinunciato = 1;
            }

            else if(vuole_secondo == SCORTE_ESAURITE)
            {
                printf("[UTENTE %d] Piatto %d terminato, cerco un'alternativa.. \n", getpid(), scelta_secondo);

                for(int i = 1; i < mem->menu_mensa.num_secondi; i++)
                {
                    int prossima_scelta = (scelta_secondo + i) % mem->menu_mensa.num_secondi;
                    
                    vuole_secondo = prendi_piatto(sem_id, SEM_STAZ_SECONDI, &piatti_presi, mem->porzioni_secondi_rimanenti, prossima_scelta, mem->menu_mensa.secondi[prossima_scelta], mem);
                    
                    if (vuole_secondo == CHIUSURA_MENSA) {
                        ha_rinunciato = 1;
                        break;
                    }

                    if(vuole_secondo == EROGAZIONE_AVVENUTA)  
                        break;
                }
                if(vuole_secondo == SCORTE_ESAURITE)
                printf("[UTENTE %d] Tutti i secondi sono terminati, passo al dolce/caffè. \n", getpid());
            }
        }
        if (ha_rinunciato || vuole_secondo == CHIUSURA_MENSA || vuole_secondo == SCORTE_ESAURITE) vuole_secondo = 0;

        if (!ha_rinunciato && vuole_dolce_caffe){
            vuole_dolce_caffe = prendi_caffe(sem_id, &piatti_presi, mem->menu_mensa.dolci[scelta_DC], mem);
            if(vuole_dolce_caffe == CHIUSURA_MENSA){
                ha_rinunciato = 1;
            }
        }
        if (ha_rinunciato || vuole_dolce_caffe == CHIUSURA_MENSA || vuole_dolce_caffe == SCORTE_ESAURITE) vuole_dolce_caffe = 0;

        float tempo_trascorso = 0.0f;

        if (ha_rinunciato) 
        {
            printf("[UTENTE %d] La mensa ha chiuso mentre ero in coda. Abbandono.\n", getpid());
            
            clock_gettime(CLOCK_MONOTONIC, &fine_attesa);
            tempo_trascorso = (float)(fine_attesa.tv_sec - inizio_attesa.tv_sec) + 
                              (float)(fine_attesa.tv_nsec - inizio_attesa.tv_nsec) / 1e9f;
            
            // sez crit
            sem_wait(sem_id, SEM_MUTEX_SHM);
            mem->statistiche_day.utenti_non_serviti++;
            mem->statistiche_day.utenti_rinunciatari_coda++;
            mem->statistiche_day.tempo_attesa_totale += tempo_trascorso;
            sem_signal(sem_id, SEM_MUTEX_SHM);
            //
        }
        else if (piatti_presi == 0)
        {
            clock_gettime(CLOCK_MONOTONIC, &fine_attesa);
            tempo_trascorso = (float)(fine_attesa.tv_sec - inizio_attesa.tv_sec) + 
                              (float)(fine_attesa.tv_nsec - inizio_attesa.tv_nsec) / 1e9f;

            
            fine_scorte(sem_id, indiceSpawn, mem);

            // sez crit
            sem_wait(sem_id, SEM_MUTEX_SHM);
            mem->statistiche_day.tempo_attesa_totale += tempo_trascorso;
            sem_signal(sem_id, SEM_MUTEX_SHM);
            //
        }
        else
        {
            
            check_componenti_gruppo(sem_id, mem, indiceSpawn);

            pagamento(msg_id, vuole_primo, vuole_secondo, vuole_dolce_caffe, indiceSpawn, tipo_ticket, sem_id, piatti_presi);

            clock_gettime(CLOCK_MONOTONIC, &fine_attesa);
            tempo_trascorso = (float)(fine_attesa.tv_sec - inizio_attesa.tv_sec) + 
                              (float)(fine_attesa.tv_nsec - inizio_attesa.tv_nsec) / 1e9f;

            consumazione(sem_id, &piatti_presi);

            // sez crit
            sem_wait(sem_id, SEM_MUTEX_SHM);
            mem->statistiche_day.utenti_serviti++;
            mem->statistiche_day.tot_primo += (unsigned int)vuole_primo;
            mem->statistiche_day.tot_secondo_contorno += (unsigned int)vuole_secondo;
            mem->statistiche_day.tot_dolce_caffe += (unsigned int)vuole_dolce_caffe;
            mem->statistiche_day.tempo_attesa_totale += tempo_trascorso;
            sem_signal(sem_id, SEM_MUTEX_SHM);
            //
        }
        sem_signal(sem_id, SEM_GIORNO_CONCLUSO); // giorno finiti
        sem_wait(sem_id, SEM_FINE_GIORNO); // si aspetta che inizi domani
    }

    shmdt(mem);
    return EXIT_SUCCESS;
}

