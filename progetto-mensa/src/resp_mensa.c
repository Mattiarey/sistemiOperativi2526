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

int main(int argc, char *argv[])
{
    // defualt
    char* nomeConfig = "../config/config_timeout.conf";
    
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
    MemoriaCondivisa* mem = shared_memory_init(&configurino);
    int sem_id = semafori_init(&configurino);
    int msg_id = msgqueue_init();
    // creare i processi figli
    printf("[RESPONSABILE] Generazione di %d operatori e %d utenti in corso\n", configurino.nof_workers, configurino.nof_users);
    // tanti operatore e operatore_cassa come NOF_WORKERS
    // tanti utenti come NOF_USERS
    // le stazioni di distribuzione
    for(int i = 0; i < configurino.nof_workers; i++) {
        /*
        pid_t pid = fork();
        if (pid == 0) {
            // Esegui operatore.c
        }
        */
    }

    // inizializzazione cassieri - operatori - utenti (serve un check)(semaforo)

    // start simulazione
    printf("[RESPONSABILE] Tutti i processi pronti. Avvio simulazione\n");
    // SIM_DURATION giorni - ogni minuto della simulazione sono N_NANO_SECS nanosecondi IRL
    // stampa statistiche giornaliere
    for (int giorno = 1; giorno <= configurino.sim_duration; giorno++) {
        
        // Risveglia operatori e utenti per il nuovo giorno
        printf("--- INIZIO GIORNO %d ---\n", giorno);
        
        long long nanosecondi_totali = 60*24*configurino.n_nano_secs;
        struct timespec tempo;
        tempo.tv_sec = nanosecondi_totali / 1000000000LL;  // Estrae i secondi interi
        tempo.tv_nsec = nanosecondi_totali % 1000000000LL; // Tiene solo il resto dei nanosecondi
        if(nanosleep(&tempo, NULL) != 0){
            ErrExit("[RESPONSABILE] Errore nello sleep");
        }
        // Chiudi le porte, ferma gli operatori
        
    }


    // terminazione
    printf("[RESPONSABILE] Giorni finiti, fine simulazione\n");
    // WIP
    // stampe statistiche finali
    printf("[RESPONSABILE] Inizio stampa statistiche finali\n");
    // WIP
    // Pulizia risorse IPC
    printf("[RESPONSABILE] Inizio pulizia risorse IPC\n");
    msgqueue_del(msg_id);
    shared_memory_del(mem);
    semafori_del(sem_id);
    // WIP
    return EXIT_SUCCESS;
}