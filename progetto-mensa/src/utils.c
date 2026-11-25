#include "../include/utils.h"

//#define NUM_PARAMETRI_MAPPA 6


void spawn(const char *exec_path, int shm_id, int sem_id, int msg_id, int indice)
{
    pid_t pid = fork();
    if (pid == -1)
    {
        ErrExit("Errore fork durante lo spawn del processo (funzione spawn)");
    }

    if (pid == 0)
    {
        char shm_buf[32];
        char sem_buf[32];
        char msg_buf[32];
        char idx_buf[32];

        // traduco gli int in "string", siccome gli argv devono essere stringhe
        if (snprintf(shm_buf, sizeof(shm_buf), "%d", shm_id) < 0 ||
            snprintf(sem_buf, sizeof(sem_buf), "%d", sem_id) < 0 ||
            snprintf(msg_buf, sizeof(msg_buf), "%d", msg_id) < 0 ||
            snprintf(idx_buf, sizeof(idx_buf), "%d", indice) < 0)
        {
            ErrExit("Errore nella conversione degli ID IPC per execve (funzione spawn)");
        }

        char *const argv_exec[] = {
            (char *)exec_path,
            shm_buf,
            sem_buf,
            msg_buf,
            idx_buf,
            NULL
        };

        execv(exec_path, argv_exec);
        ErrExit("Errore execv del worker (funzione spawn)");
    }
}


void leggi_config(const char *nome, Configurazione *config)
{

    FILE *file = fopen(nome, "r");
    if (file == NULL)
    {
        ErrExit("Impossibile aprire il file di configurazione");
    }

    // Lookup table completa associata ai campi del file config
    MappaConfig mappa[] = {
        // --- Tempi e Durata ---
        {"SIM_DURATION", &config->sim_duration, TYPE_INT},
        {"N_NANO_SECS", &config->n_nano_secs, TYPE_INT},
        
        // --- Processi ---
        {"NOF_WORKERS", &config->nof_workers, TYPE_INT},
        {"NOF_USERS", &config->nof_users, TYPE_INT},
        {"N_NEW_USERS", &config->n_new_users, TYPE_INT}, 
        {"MAX_USERS_PER_GROUP", &config->max_users_per_group, TYPE_INT}, 
        
        // --- Tempi Medi di Servizio ---
        {"AVG_SRVC_PRIMI", &config->avg_srvc_primi, TYPE_INT},
        {"AVG_SRVC_MAIN_COURSE", &config->avg_srvc_main_course, TYPE_INT},
        {"AVG_SRVC_COFFEE", &config->avg_srvc_coffee, TYPE_INT},
        {"AVG_SRVC_CASSA", &config->avg_srvc_cassa, TYPE_INT},
        
        // --- Postazioni per Stazione ---
        {"NOF_WK_SEATS_PRIMI", &config->nof_wk_seats_primi, TYPE_INT},
        {"NOF_WK_SEATS_SECONDI", &config->nof_wk_seats_secondi, TYPE_INT},
        {"NOF_WK_SEATS_COFFEE", &config->nof_wk_seats_coffee, TYPE_INT},
        {"NOF_WK_SEATS_CASSA", &config->nof_wk_seats_cassa, TYPE_INT},
        
        // --- Logistica Tavoli e Cibo ---
        {"NOF_TABLE_SEATS", &config->nof_table_seats, TYPE_INT},
        {"MAX_PORZIONI_PRIMI", &config->max_porzioni_primi, TYPE_INT},
        {"MAX_PORZIONI_SECONDI", &config->max_porzioni_secondi, TYPE_INT},
        {"AVG_REFILL_PRIMI", &config->avg_refill_primi, TYPE_INT},
        {"AVG_REFILL_SECONDI", &config->avg_refill_secondi, TYPE_INT},
        {"AVG_REFILL_TIME", &config->avg_refill_time, TYPE_INT}, 
        
        // --- Costi ---
        {"PRICE_PRIMI", &config->price_primi, TYPE_FLOAT},
        {"PRICE_SECONDI", &config->price_secondi, TYPE_FLOAT},
        {"PRICE_COFFEE", &config->price_coffee, TYPE_FLOAT},
        
        // --- Comportamento e Terminazione ---
        {"NOF_PAUSE", &config->nof_pause, TYPE_INT},
        {"STOP_DURATION", &config->stop_duration, TYPE_INT},
        {"OVERLOAD_THRESHOLD", &config->overload_threshold, TYPE_INT}
    };

    char riga[256], chiave[128], valore[128];
    while(fgets(riga, sizeof(riga), file)!= NULL){

        // si skippa la riga vuota
        if(riga[0] == '\n' || riga[0] == '#') continue;

        // se sscanf riempie sia chiave che valore
        if(sscanf(riga, "%127[^=]=%127[^\n]", chiave, valore) == 2){
            bool trovato = false;


            size_t num_parametri = sizeof(mappa) / sizeof(mappa[0]);
            for (size_t i = 0; i < num_parametri; i++)
            {
                if(strcmp(chiave, mappa[i].chiave) == 0){

                    if(mappa[i].tipo == TYPE_INT)
                        *((int *)mappa[i].indirizzo_variabile) = atoi(valore);
                    else if (mappa[i].tipo == TYPE_FLOAT)
                        *((float *)mappa[i].indirizzo_variabile) = (float)atof(valore);

                    trovato = true;
                    break;
                }
            }
            if(!trovato){
                fprintf(stderr, "Warning: parametro sconosciuto: '%s'\n", chiave);
            }
        }
    }
    fclose(file);
}


int assegna_ruoli(Configurazione *config, MemoriaCondivisa *mem){

    if (config->nof_workers < 4) {
        fprintf(stderr, "Errore: lavoratori insufficienti per coprire le 4 stazioni.\n");
        return -1;
    }

    int posti_max[4] = {config->nof_wk_seats_primi, config->nof_wk_seats_secondi, config->nof_wk_seats_coffee, config->nof_wk_seats_cassa};
    int tempi_medi[4] = {config->avg_srvc_primi, config->avg_srvc_main_course, config->avg_srvc_coffee, config->avg_srvc_cassa};
    int ruoli_enum[4] = {RUOLO_PRIMI, RUOLO_SECONDI, RUOLO_COFFEE, RUOLO_CASSA};

    //int cap_tot = 0;
    int totale_tempi = 0;

    for (int i = 0; i < 4; i++) {
        if (posti_max[i] < 1) {
            fprintf(stderr, "Errore: la stazione %d non ha postazioni disponibili.\n", i);
            return -1;
        }
        //cap_tot += posti_max[i];
        totale_tempi += tempi_medi[i];
    }

    /*if (config->nof_workers > cap_tot) {
        fprintf(stderr, "Errore: lavoratori (%d) superiori alle postazioni totali (%d).\n", 
                config->nof_workers, cap_tot);
        return -1;
    }*/


    if (totale_tempi <= 0) {
        fprintf(stderr, "Errore: la somma dei tempi medi di servizio deve essere maggiore di 0.\n");
        return -1;
    }

    int lavoratori_da_distribuire = config->nof_workers - 4; // copertura minima
    int assegnati[4] = {1, 1, 1, 1};

    // assegnazione pesata
    for (int i = 0; i < 4; i++) {

        int extra = (tempi_medi[i] * lavoratori_da_distribuire) / totale_tempi;
        
        // limitazione al numero massimo di postazioni fisiche
        if (assegnati[i] + extra > posti_max[i]) {
            extra = posti_max[i] - assegnati[i]; 
        }
        assegnati[i] += extra;
    }

    // assegnazione rimasti
    int totale_assegnati = assegnati[0] + assegnati[1] + assegnati[2] + assegnati[3];
    int rimasti = config->nof_workers - totale_assegnati;

    while (rimasti > 0) {
        int indice_max = -1;
        int tempo_max = -1;

        // cerca la stazione con tempo maggiore che non sia ancora piena
        for (int i = 0; i < 4; i++) {
            if (assegnati[i] < posti_max[i] && tempi_medi[i] > tempo_max) {
                tempo_max = tempi_medi[i];
                indice_max = i;
            }
        }

        // no stazioni con posti liberi
        if (indice_max == -1) break; 

        assegnati[indice_max]++;
        rimasti--;
    }

    // scrittura in memoria
    int worker_corrente = 0;
    for (int i = 0; i < 4; i++) {
        mem->operatori_attivi[ruoli_enum[i]] = assegnati[i];
        for (int j = 0; j < assegnati[i]; j++) {
            mem->ruolo_operatore[worker_corrente++] = ruoli_enum[i];
        }
    }

    while(worker_corrente < config->nof_workers) 
    {
        mem->ruolo_operatore[worker_corrente++] = RUOLO_NON_ASSEGNATO;
    }

    return 0;
}

void leggi_menu(const char *filename, Menu *menu){
    FILE *file = fopen(filename, "r");
    if (file == NULL) {
        ErrExit("Errore durante l'apertura del file menu.txt");
    }

    menu->num_primi = 0;
    menu->num_secondi = 0;
    menu->num_dolci = 0;

    char buffer[256];

    while (fgets(buffer, sizeof(buffer), file) != NULL) {

        buffer[strcspn(buffer, "\r\n")] = 0;

        if (buffer[0] == '\0' || buffer[0] == '#') {
            continue;
        }

        // menù chiave:valore
        if (buffer[1] == ':') {
            char tipo = buffer[0];
            char *nome_piatto = buffer + 2;

            // i piatti oltre a MAX_OPZ_MENU vengono ignorati
            if (tipo == 'P' && menu->num_primi < MAX_OPZ_MENU) {
                strncpy(menu->primi[menu->num_primi], nome_piatto, MAX_LEN_NOME - 1);
                menu->primi[menu->num_primi][MAX_LEN_NOME - 1] = '\0';
                menu->num_primi++;
            } 
            else if (tipo == 'S' && menu->num_secondi < MAX_OPZ_MENU) {
                strncpy(menu->secondi[menu->num_secondi], nome_piatto, MAX_LEN_NOME - 1);
                menu->secondi[menu->num_secondi][MAX_LEN_NOME - 1] = '\0';
                menu->num_secondi++;
            } 
            else if (tipo == 'D' && menu->num_dolci < MAX_OPZ_MENU) {
                strncpy(menu->dolci[menu->num_dolci], nome_piatto, MAX_LEN_NOME - 1);
                menu->dolci[menu->num_dolci][MAX_LEN_NOME - 1] = '\0';
                menu->num_dolci++;
            }
        }
    }
    fclose(file);
}


void salva_info_ipc(const char *filepath, int shm_id, int sem_id, int msg_id)
{
    char temp_path[PATH_MAX];
    int n = snprintf(temp_path, sizeof(temp_path), "%s.tmp", filepath);
    if (n < 0 || (size_t)n >= sizeof(temp_path)) {
        ErrExit("Errore nella costruzione del percorso temporaneo IPC");
    }

    FILE *file = fopen(temp_path, "w");
    if (file == NULL) {
        ErrExit("Impossibile creare il file temporaneo degli ID IPC");
    }

    if (fprintf(file, "%d\n%d\n%d\n", shm_id, sem_id, msg_id) < 0) {
        fclose(file);
        unlink(temp_path);
        ErrExit("Errore durante la scrittura degli ID IPC sul file temporaneo");
    }

    if (fclose(file) != 0) {
        unlink(temp_path);
        ErrExit("Errore durante la chiusura del file temporaneo IPC");
    }

    // Pubblicazione atomica sul file system
    if (rename(temp_path, filepath) == -1) {
        unlink(temp_path);
        ErrExit("Errore nella rinomina atomica del file IPC");
    }
}

int leggi_info_ipc(const char *filepath, InfoIPC *info)
{
    if (info == NULL) {
        return -1;
    }

    FILE *file = fopen(filepath, "r");
    if (file == NULL) {
        return -1;
    }

    if (fscanf(file, "%d\n%d\n%d\n", &info->shm_id, &info->sem_id, &info->msg_id) != 3) {
        fclose(file);
        return -1;
    }

    fclose(file);
    return 0;
}

void rimuovi_info_ipc(const char *filepath)
{
    if (unlink(filepath) == -1 && errno != ENOENT) {
        perror("Warning: errore durante la rimozione del file di stato IPC");
    }
}