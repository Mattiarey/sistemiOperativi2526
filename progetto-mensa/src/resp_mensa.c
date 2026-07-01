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

#define PATH_CONFIG "../config/config_timeout.conf"
#define PATH_OPERATORE "../bin/operatore"
#define PATH_UTENTE "../bin/utente"

int main(int argc, char *argv[])
{
    // defualt
    char* nomeConfig = PATH_CONFIG;
    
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


    // creare i processi figli

    printf("[RESPONSABILE] Generazione di %d operatori e %d utenti in corso\n", configurino.nof_workers, configurino.nof_users);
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
    for (int giorno = 1; giorno <= configurino.sim_duration; giorno++) {
        
        
        mem->giorno_in_corso = giorno;
        // ripristino porzioni
        mem->porzioni_primi_rimanenti = configurino.avg_refill_primi;
        mem->porzioni_secondi_rimanenti = configurino.avg_refill_secondi;

        assegna_ruoli(&configurino, mem);        
        
        int processi_da_svegliare = configurino.nof_workers + configurino.nof_users;

        printf("[RESPONSABILE] Apertura mensa giorno %d. Sveglio %d processi.\n", giorno, processi_da_svegliare);

        for (int i = 0; i < processi_da_svegliare; i++) {
            sem_signal(sem_id, SEM_INIZIO_GIORNO);
        }
        
        long long nanosecondi_totali = 60*24*configurino.n_nano_secs;
        struct timespec tempo;
        tempo.tv_sec = nanosecondi_totali / 1000000000LL;  // Estrae i secondi interi
        tempo.tv_nsec = nanosecondi_totali % 1000000000LL; // Tiene solo il resto dei nanosecondi

        if(nanosleep(&tempo, NULL) != 0){
            ErrExit("[RESPONSABILE] Errore nello sleep");
        }
        printf("[RESPONSABILE] Fine del giorno %d. Blocco ingressi.\n", giorno);
        for (int i = 0; i < processi_da_svegliare; i++) {
            sem_signal(sem_id, SEM_FINE_GIORNO);
        }
    }


    // terminazione
    printf("[RESPONSABILE] Giorni finiti, fine simulazione\n");
    mem->sim_attiva = 0;

    int processi_totali = configurino.nof_workers + configurino.nof_users;

    printf("[RESPONSABILE] Risveglio processi per terminazione...\n");
    // 2. Sveglia tutti i figli che sono rimasti bloccati ad aspettare l'inizio del giorno 6
    for (int i = 0; i < processi_totali; i++) {
        sem_signal(sem_id, SEM_INIZIO_GIORNO);
    }

    printf("[RESPONSABILE] Attesa terminazione processi figli...\n");
    // 3. Attende la terminazione naturale di tutti i figli
    for (int i = 0; i < processi_totali; i++) {
        wait(NULL);
    }
    printf("[RESPONSABILE] Tutti i processi figli sono terminati correttamente.\n");

    
    // stampe statistiche finali
    printf("[RESPONSABILE] Inizio stampa statistiche finali\n");
    // WIP
    // Pulizia risorse IPC
    printf("[RESPONSABILE] Inizio pulizia risorse IPC\n");
    msgqueue_del(msg_id);
    shared_memory_del(mem, shm_id);
    semafori_del(sem_id);
    // WIP
    return EXIT_SUCCESS;
}