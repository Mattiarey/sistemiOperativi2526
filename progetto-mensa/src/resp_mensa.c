// File per il responsabile mensa
// si chiama così però alla fine è il main
#include <sys/wait.h>
#include <time.h>
#include <signal.h>
#include "../include/utils.h"
#include "../include/statistiche.h"

#define PATH_CONFIG_FILE "../config/config_timeout.conf"
#define PATH_OPERATORE "../bin/operatore"
#define PATH_UTENTE "../bin/utente"
#define PATH_MENU "../config/menu.txt"
#define PATH_STATS "../bin/statistiche_output.csv"

static volatile sig_atomic_t stop_richiesto = 0;

static void sig_handler(int sig)
{
    (void)sig;
    stop_richiesto = 1;
}

int main(int argc, char *argv[])
{
    // defualt
    char *nomeConfig = PATH_CONFIG_FILE;

    if (argc == 2)
    {
        // L'utente ha passato un file specifico
        // printf("File config pinzato\n");
        nomeConfig = argv[1];
    }
    else if (argc > 2)
    {
        fprintf(stderr, "Uso: %s [file_configurazione.conf]\n", argv[0]);
        return EXIT_FAILURE;
    }

    srand((unsigned int)time(NULL));
    // leggere i file config
    Configurazione configurino;
    leggi_config(nomeConfig, &configurino);
    printf("[RESPONSABILE] Configurazione caricata. Giorni di simulazione: %d\n", configurino.sim_duration);

    Menu temp_menu;
    leggi_menu(PATH_MENU, &temp_menu);

    // init signal handler per gestire i sigint e i sigterm
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = sig_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;

    if (sigaction(SIGINT, &sa, NULL) == -1 || sigaction(SIGTERM, &sa, NULL) == -1)
    {
        ErrExit("[RESPONSABILE] Errore nell'installazione del signal handler");
    }

    // creazione risorse IPC
    printf("[RESPONSABILE] Creazione risorse IPC in corso\n");
    int shm_id = -1;
    MemoriaCondivisa *mem = shared_memory_init(&configurino, &shm_id);
    mem->menu_mensa = temp_menu;
    int sem_id = semafori_init(&configurino);
    int msg_id = msgqueue_init();

    printf("[RESPONSABILE] Menu caricato: %d Primi, %d Secondi, %d Dolci/Caffè.\n", mem->menu_mensa.num_primi, mem->menu_mensa.num_secondi, mem->menu_mensa.num_dolci);
    if (mem->menu_mensa.num_primi == 0 ||
        mem->menu_mensa.num_secondi == 0 ||
        mem->menu_mensa.num_dolci == 0)
    {
        fprintf(stderr, "[RESPONSABILE] ERRORE: il menu deve contenere almeno un elemento per categoria.\n");
        shared_memory_del(mem, shm_id);
        semafori_del(sem_id);
        msgqueue_del(msg_id);
        return EXIT_FAILURE;
    }

    salva_info_ipc(PATH_IPC_FILE, shm_id, sem_id, msg_id);

    stats statistiche_sim;
    memset(&statistiche_sim, 0, sizeof(stats));
    initCSV(PATH_STATS);

    // creare i processi figli
    printf("[RESPONSABILE] Generazione di %d operatori e %d utenti in corso\n", configurino.nof_workers, configurino.nof_users);

    for (int i = 0; i < configurino.nof_workers; i++)
    {
        spawn(PATH_OPERATORE, shm_id, sem_id, msg_id, i);
        // il ruolo verrà deciso basandosi su i
    }

    if (configurino.nof_users > MAX_GRUPPI || configurino.max_users_per_group <= 0)
    {
        fprintf(stderr, "[RESPONSABILE] ERRORE: configurazione utenti/gruppi non valida.\n");
        rimuovi_info_ipc(PATH_IPC_FILE);
        msgqueue_del(msg_id);
        shared_memory_del(mem, shm_id);
        semafori_del(sem_id);
        return EXIT_FAILURE;
    }

    int utenti_creati = 0;
    int id_gruppo_corrente = 0;
    while (utenti_creati < configurino.nof_users)
    {
        int dim_gruppo = (rand() % configurino.max_users_per_group) + 1;

        if (utenti_creati + dim_gruppo > configurino.nof_users)
        {
            dim_gruppo = configurino.nof_users - utenti_creati;
        }

        mem->componenti_gruppo[id_gruppo_corrente] = dim_gruppo;
        mem->arrivati_in_cassa[id_gruppo_corrente] = 0;

        for (int k = 0; k < dim_gruppo; k++)
        {
            spawn(PATH_UTENTE, shm_id, sem_id, msg_id, id_gruppo_corrente);
            utenti_creati++;
        }

        id_gruppo_corrente++;
    }

    /*for(int i = 0; i < configurino.nof_users; i++){
        spawn(PATH_UTENTE, shm_id, sem_id, msg_id, i);
    }*/

    int totale_figli = configurino.nof_workers + configurino.nof_users;
    for (int i = 0; i < totale_figli; i++)
    {
        sem_wait(sem_id, SEM_SYNC);
    }

    // start simulazione
    printf("[RESPONSABILE] Tutti i processi pronti. Avvio simulazione\n");
    // SIM_DURATION giorni - ogni minuto della simulazione sono N_NANO_SECS nanosecondi IRL

    // Da ricalcolare ogni  volta, pk possono essere aggiunti in ogni momento
    // int processi_totali = configurino.nof_workers + configurino.nof_users;
    int processi_totali;

    int giorni_simulati = 0;
    const char *causa_terminazione;

    for (int giorno = 1; giorno <= configurino.sim_duration && !stop_richiesto; giorno++)
    {

        mem->giorno_in_corso = giorno;

        // ripristino porzioni
        for (int i = 0; i < mem->menu_mensa.num_primi; i++)
        {
            mem->porzioni_primi_rimanenti[i] = configurino.avg_refill_primi;
        }
        for (int i = 0; i < mem->menu_mensa.num_secondi; i++)
        {
            mem->porzioni_secondi_rimanenti[i] = configurino.avg_refill_secondi;
        }
        // azzeramento richieste di pausa
        sem_wait(sem_id, SEM_MUTEX_SHM);
        for (int i = 1; i <= NUM_STAZIONI; i++)
        {
            mem->operatore_in_pausa_ruolo[i] = 0;
            mem->rientri_in_attesa[i] = 0;
        }
        memset(mem->arrivati_in_cassa, 0, sizeof(mem->arrivati_in_cassa));
        sem_signal(sem_id, SEM_MUTEX_SHM);

        if (assegna_ruoli(&configurino, mem) == -1)
        {
            fprintf(stderr, "[RESPONSABILE] ERRORE: Impossibile assegnare i ruoli. Configurazione non valida.\n");
            // fine anticipata
            causa_terminazione = "ERRORE_ASSEGNAZIONE_RUOLI";
            mem->sim_attiva = 0;

            // l'idea è svegliare tutti i processi così che si accorgano che è tutto finito
            sem_wait(sem_id, SEM_MUTEX_SHM);
            processi_totali = configurino.nof_workers + mem->utenti_totali;
            sem_signal(sem_id, SEM_MUTEX_SHM);
            break;
        }

        sem_wait(sem_id, SEM_MUTEX_SHM);
        processi_totali = configurino.nof_workers + mem->utenti_totali;
        mem->mensa_aperta = 1;
        sem_signal(sem_id, SEM_MUTEX_SHM);

        printf("[RESPONSABILE] Apertura mensa giorno %d. Sveglio %d processi\n", giorno, processi_totali);

        

        for (int i = 0; i < processi_totali; i++)
        {
            sem_signal(sem_id, SEM_INIZIO_GIORNO);
        }

        int minuti_tot_giorno = 24 * 60;
        int passi_refill = minuti_tot_giorno / configurino.avg_refill_time;
        int tempo_rimanente_giorno = minuti_tot_giorno;

        for (int i = 0; i < passi_refill && tempo_rimanente_giorno > 0; i++)
        {
            // calcolo avg
            int variazione_max = (configurino.avg_refill_time * 20) / 100;
            int offset = (rand() % (variazione_max * 2 + 1)) - variazione_max;
            int tempo_refill_attuale = configurino.avg_refill_time + offset;
            if (tempo_refill_attuale > tempo_rimanente_giorno)
            {
                tempo_refill_attuale = tempo_rimanente_giorno;
            }

            // sleep del refill
            long long nsecs_intervallo = (long long)tempo_refill_attuale * configurino.n_nano_secs;
            struct timespec tempo;
            tempo.tv_sec = nsecs_intervallo / 1000000000LL;
            tempo.tv_nsec = nsecs_intervallo % 1000000000LL;

            if (nanosleep(&tempo, NULL) != 0)
            {
                if (errno == EINTR)
                {
                    break;
                }
                ErrExit("[RESPONSABILE] Errore nello sleep del refill");
            }
            if (stop_richiesto)
            {
                break;
            }
            tempo_rimanente_giorno -= tempo_refill_attuale;

            // Refill
            // sezione critica
            sem_wait(sem_id, SEM_MUTEX_SHM);
            int check = 0;

            // Refill Primi
            for (int j = 0; j < mem->menu_mensa.num_primi; j++)
            {
                if (mem->porzioni_primi_rimanenti[j] < configurino.max_porzioni_primi)
                    check = 1;

                mem->porzioni_primi_rimanenti[j] += configurino.avg_refill_primi;
                if (mem->porzioni_primi_rimanenti[j] > configurino.max_porzioni_primi)
                    mem->porzioni_primi_rimanenti[j] = configurino.max_porzioni_primi;

                // printf("[DEBUG OVERFLOW] Refill Primo %d completato. Lo Spezzatino (Secondo 0) ha ora %d porzioni! \n", j, mem->porzioni_secondi_rimanenti[0]);
            }

            // Refill Secondi
            for (int j = 0; j < mem->menu_mensa.num_secondi; j++)
            {
                if (mem->porzioni_secondi_rimanenti[j] < configurino.max_porzioni_secondi)
                    check = 1;

                mem->porzioni_secondi_rimanenti[j] += configurino.avg_refill_secondi;
                if (mem->porzioni_secondi_rimanenti[j] > configurino.max_porzioni_secondi)
                    mem->porzioni_secondi_rimanenti[j] = configurino.max_porzioni_secondi;
            }

            sem_signal(sem_id, SEM_MUTEX_SHM);

            // ho notato che questa parte rallenta di tantissimo il coso, ma credo che ci siano poche parti alleggeribili
            (void)check;
            /*if(check == 1)
                printf("[RESPONSABILE] Refill banconi eseguito dopo %d minuti.\n", tempo_refill_attuale);*/
        }

        // può capitare che avanzi del tempo
        if (!stop_richiesto && tempo_rimanente_giorno > 0)
        {
            long long nanosecondi_residui = (long long)tempo_rimanente_giorno * configurino.n_nano_secs;
            struct timespec tempo_residuo;
            tempo_residuo.tv_sec = nanosecondi_residui / 1000000000LL;
            tempo_residuo.tv_nsec = nanosecondi_residui % 1000000000LL;
            if (nanosleep(&tempo_residuo, NULL) != 0 && errno != EINTR)
            {
                ErrExit("[RESPONSABILE] Errore nello sleep residuo");
            }
        }

        if (stop_richiesto)
        {
            printf("\n[RESPONSABILE] Segnale di interruzione ricevuto. Avvio procedura di arresto...\n");
            mem->mensa_aperta = 0;
            mem->sim_attiva = 0;
            break;
        }

        printf("[RESPONSABILE] Fine del giorno %d. Chiudo la mensa\n", giorno);

        sem_wait(sem_id, SEM_MUTEX_SHM);
        mem->mensa_aperta = 0;
        processi_totali = configurino.nof_workers + mem->utenti_totali;
        sem_signal(sem_id, SEM_MUTEX_SHM);

        for (int i = 0; i < processi_totali; i++)
        {
            sem_wait(sem_id, SEM_GIORNO_CONCLUSO);
        }

        pulisci_ipc_fine_giorno(sem_id, msg_id);

        giorni_simulati = giorno;

        stats stats_giorno = mem->statistiche_day;
        stats_giorno.avanzati_primo = 0;
        stats_giorno.avanzati_secondo_contorno = 0;
        stats_giorno.avanzati_dolce_caffe = 0;

        for (int j = 0; j < mem->menu_mensa.num_primi; j++)
        {
            stats_giorno.avanzati_primo += (unsigned int)mem->porzioni_primi_rimanenti[j];
        }
        for (int j = 0; j < mem->menu_mensa.num_secondi; j++)
        {
            stats_giorno.avanzati_secondo_contorno += (unsigned int)mem->porzioni_secondi_rimanenti[j];
        }

        creaStatsTotali(stats_giorno, &statistiche_sim);
        statistiche_sim.num_operatori_attivi = mem->operatori_attivi_sim;

        printf("[RESPONSABILE] Statistiche fine giorno %d\n", giorno);
        stampaStats(stats_giorno, giorno, STATS_DAY);
        //stampaStats(statistiche_sim, giorni_simulati, STATS_TOT);
        scriviStatsCSV(PATH_STATS, stats_giorno, giorno, STATS_DAY);

        if (stats_giorno.utenti_rinunciatari_coda > configurino.overload_threshold)
        {
            printf("[RESPONSABILE] SOGLIA SUPERATA: Fine simulazione per overload di utenti in coda\n");
            causa_terminazione = "OVERLOAD";
            mem->sim_attiva = 0;
            break;
        }

        resetStats(&mem->statistiche_day);

        sem_wait(sem_id, SEM_MUTEX_SHM);
        processi_totali = configurino.nof_workers + mem->utenti_totali;
        sem_signal(sem_id, SEM_MUTEX_SHM);

        // I figli devono passare al giorno successivo solo se ce n'è uno
        if (giorno < configurino.sim_duration)
        {
            for (int i = 0; i < processi_totali; i++)
            {
                sem_signal(sem_id, SEM_FINE_GIORNO);
            }
        }
    }

    if (mem->sim_attiva != 0)
    {
        // terminazione
        printf("[RESPONSABILE] Giorni finiti, fine simulazione\n");
        mem->sim_attiva = 0;
    }

    printf("[RESPONSABILE] Risveglio processi per terminazione...\n");

    sem_wait(sem_id, SEM_MUTEX_SHM);
    processi_totali = configurino.nof_workers + mem->utenti_totali;
    sem_signal(sem_id, SEM_MUTEX_SHM);

    for (int i = 0; i < processi_totali; i++)
    {
        sem_signal(sem_id, SEM_INIZIO_GIORNO);
        sem_signal(sem_id, SEM_FINE_GIORNO);
    }

    printf("[RESPONSABILE] Attesa terminazione processi figli...\n");

    statistiche_sim.num_operatori_attivi = mem->operatori_attivi_sim;
    
    if (causa_terminazione == NULL)
    {
        causa_terminazione = (!stop_richiesto) ? "SIM_DURATION raggiunta" : "Ricevuto segnale di stop";
    }

    int errori_figli = 0;
    int stato;
    pid_t ret_val;

    // PRESO DA UN ESERCIZIO DI LABORATORIO
    while (true)
    {
        ret_val = wait(&stato);
        if(ret_val == -1){
            if(errno == ECHILD) 
                break;
            if(errno == EINTR)
                continue;
            
        }
        else if (WIFSIGNALED(stato))
        {
            if (!(stop_richiesto && WTERMSIG(stato) == SIGINT))
            {
                fprintf(stderr, "[RESPONSABILE] ERRORE: processo figlio terminato dal segnale %d\n",
                        WTERMSIG(stato));
                errori_figli++;
            }
        }
        else if (WIFEXITED(stato) && WEXITSTATUS(stato) != EXIT_SUCCESS)
        {
            fprintf(stderr, "[RESPONSABILE] ERRORE: processo figlio terminato con codice %d\n",
                    WEXITSTATUS(stato));
            errori_figli++;
        }
    }

    if (errori_figli == 0)
    {
        printf("[RESPONSABILE] Tutti i processi figli sono terminati correttamente.\n");
    }
    else
    {
        fprintf(stderr, "[RESPONSABILE] %d processo/i figlio/i terminato/i con problemi.\n",
                errori_figli);
    }

    statistiche_sim.num_operatori_attivi = mem->operatori_attivi_sim;
    causa_terminazione = (!stop_richiesto) ? "SIM_DURATION raggiunta" : "Ricevuto segnale di stop";

    // stampe statistiche finali
    printf("\n[RESPONSABILE] Causa di terminazione: %s\n", causa_terminazione);
    printf("[RESPONSABILE] Inizio stampa statistiche finali\n");
    stampaStats(statistiche_sim, giorni_simulati, STATS_TOT);
    scriviStatsCSV(PATH_STATS, statistiche_sim, giorni_simulati, STATS_TOT);

    // Pulizia risorse IPC
    printf("[RESPONSABILE] Inizio pulizia risorse IPC\n");
    rimuovi_info_ipc(PATH_IPC_FILE);
    msgqueue_del(msg_id);
    shared_memory_del(mem, shm_id);
    semafori_del(sem_id);

    return errori_figli == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}