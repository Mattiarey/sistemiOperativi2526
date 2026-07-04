// File per il responsabile mensa
// si chiama così però alla fine è il main
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h> // posix merda
#include <sys/wait.h>
#include <time.h>

#include "../include/utils.h"
#include "../include/types.h"
#include "../include/ipc.h"
#include "../include/statistiche.h"

#define PATH_CONFIG_FILE "../config/config_timeout.conf"
#define PATH_OPERATORE "../bin/operatore"
#define PATH_UTENTE "../bin/utente"

int main(int argc, char *argv[])
{
    // defualt
    char* nomeConfig = PATH_CONFIG_FILE;
    
    if (argc == 2) {
        // L'utente ha passato un file specifico 
        nomeConfig = argv[1];
    } else if (argc > 2) {
        // probabilmente passando il file config in questo modo ci saranno problemi con il path
        // funziona solamente se usi il path completo, non quello relativo
        fprintf(stderr, "Uso: %s [file_configurazione.conf]\n", argv[0]);
        return EXIT_FAILURE;
    }

    // leggere i file config
    Configurazione configurino;
    leggi_config(nomeConfig, &configurino);
    printf("[RESPONSABILE] Configurazione caricata. Giorni di simulazione: %d\n", configurino.sim_duration);

    // creazione risorse IPC
    printf("[RESPONSABILE] Creazione risorse IPC in corso\n");
    int shm_id = -1;
    MemoriaCondivisa* mem = shared_memory_init(&configurino, &shm_id);
    int sem_id = semafori_init(&configurino);
    int msg_id = msgqueue_init();

    stats statistiche_sim;
    memset(&statistiche_sim, 0, sizeof(stats));

    // creare i processi figli

    printf("[RESPONSABILE] Generazione di %d operatori e %d utenti in corso\n", configurino.nof_workers, configurino.nof_users);
    
    // !!!!!! È davvero necessario dire anche il ruolo? Perché era stato messo per operatore, però ora viene deciso in un altro modo
    for(int i = 0; i < configurino.nof_workers; i++) {
        spawn(PATH_OPERATORE, shm_id, sem_id, msg_id, i, "operatore");
        // il ruolo verrà deciso basandosi su i
    }
    for(int i = 0; i < configurino.nof_users; i++){
        spawn(PATH_UTENTE, shm_id, sem_id, msg_id, i, "utente");
    }

    
    int totale_figli = configurino.nof_workers + configurino.nof_users;
    for (int i = 0; i < totale_figli; i++) {
        sem_wait(sem_id, SEM_SYNC);
    }

    // start simulazione
    printf("[RESPONSABILE] Tutti i processi pronti. Avvio simulazione\n");
    // SIM_DURATION giorni - ogni minuto della simulazione sono N_NANO_SECS nanosecondi IRL
    // stampa statistiche giornaliere

    int processi_totali = configurino.nof_workers + configurino.nof_users;

    for (int giorno = 1; giorno <= configurino.sim_duration; giorno++) {
        
        mem->giorno_in_corso = giorno;

        for(int i = 0; i < OPZIONI_PIATTI; i++)
        {
            // ripristino porzioni
            mem->porzioni_primi_rimanenti[i] = configurino.avg_refill_primi;
            mem->porzioni_secondi_rimanenti[i] = configurino.avg_refill_secondi;
        }

        assegna_ruoli(&configurino, mem);        

        printf("[RESPONSABILE] Apertura mensa giorno %d. Sveglio %d processi\n", giorno, processi_totali);

        for (int i = 0; i < processi_totali; i++) {
            sem_signal(sem_id, SEM_INIZIO_GIORNO);
        }
        

        int minuti_tot_giorno = 24 * 60;
        int passi_refill = minuti_tot_giorno / configurino.avg_refill_time;

        for(int i = 0; i < passi_refill; i++)
        {
            // Intervallo senza refill
            long long nsecs_intervallo = (long long)configurino.avg_refill_time * configurino.n_nano_secs;
            usleep((__useconds_t)(nsecs_intervallo / 1000));

            // Refill
            sem_wait(sem_id, SEM_MUTEX_SHM);
            int check = 0;

            for(int j = 0; j < OPZIONI_PIATTI; j++)
            {
                if(mem->porzioni_primi_rimanenti[j] < configurino.max_porzioni_primi || mem->porzioni_secondi_rimanenti[j] < configurino.max_porzioni_secondi)
                    check = 1;

                mem->porzioni_primi_rimanenti[j] += configurino.avg_refill_primi;
                if(mem->porzioni_primi_rimanenti[j] > configurino.max_porzioni_primi)
                    mem->porzioni_primi_rimanenti[j] = configurino.max_porzioni_primi;

                mem->porzioni_secondi_rimanenti[j] += configurino.avg_refill_secondi;
                if(mem->porzioni_secondi_rimanenti[j] > configurino.max_porzioni_secondi)
                    mem->porzioni_secondi_rimanenti[j] = configurino.max_porzioni_secondi;
            }

            sem_signal(sem_id, SEM_MUTEX_SHM);

            //Stampa solo se ha effettivamente refillato
            if(check == 1)
                printf("[RESPONSABILE] Passati 10 minuti, eseguo refill banconi \n");
        }
        /*long long nanosecondi_totali = 60*24*configurino.n_nano_secs;
        struct timespec tempo;
        tempo.tv_sec = nanosecondi_totali / 1000000000LL;  // Estrae i secondi interi
        tempo.tv_nsec = nanosecondi_totali % 1000000000LL; // Tiene solo il resto dei nanosecondi

        if(nanosleep(&tempo, NULL) != 0){
            ErrExit("[RESPONSABILE] Errore nello sleep");
        }*/

        printf("[RESPONSABILE] Fine del giorno %d. Chiudo la mensa\n", giorno);
        for (int i = 0; i < processi_totali; i++) {
            sem_signal(sem_id, SEM_FINE_GIORNO);
        }
        printf("[RESPONSABILE] Inizio stampa statistiche del giorno %d\n", giorno);
        stampaStats(mem->statistiche_day, mem->giorno_in_corso, STATS_DAY);
        creaStatsTotali(mem->statistiche_day, &statistiche_sim);
        resetStats(&mem->statistiche_day);
    }


    // terminazione
    printf("[RESPONSABILE] Giorni finiti, fine simulazione\n");
    mem->sim_attiva = 0;


    printf("[RESPONSABILE] Risveglio processi per terminazione...\n");
    // sveglia di tutti i figli che sono rimasti bloccati ad aspettare l'inizio del giorno 6
    for (int i = 0; i < processi_totali; i++) {
        sem_signal(sem_id, SEM_INIZIO_GIORNO);
    }

    printf("[RESPONSABILE] Attesa terminazione processi figli...\n");
    // attendere la terminazione naturale di tutti i figli
    for (int i = 0; i < processi_totali; i++) {
        wait(NULL);
    }
    printf("[RESPONSABILE] Tutti i processi figli sono terminati correttamente.\n");

    
    // stampe statistiche finali
    printf("[RESPONSABILE] Inizio stampa statistiche finali\n");
    stampaStats(statistiche_sim, configurino.sim_duration, STATS_TOT);


    // Pulizia risorse IPC
    printf("[RESPONSABILE] Inizio pulizia risorse IPC\n");
    msgqueue_del(msg_id);
    shared_memory_del(mem, shm_id);
    semafori_del(sem_id);

    
    return EXIT_SUCCESS;
}