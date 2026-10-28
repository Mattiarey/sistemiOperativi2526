#include "../include/utils.h"
#include "../include/ipc.h"
#include <sys/shm.h>

#define PATH_CONFIG_FILE "../config/config_timeout.conf"
#define PATH_UTENTE "../bin/utente"

int main(int argc, char *argv[])
{
    if (argc != 4)
    {
        fprintf(stderr, "Uso: %s <shm_id> <sem_id> <msg_id>\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    int shm_id = atoi(argv[1]);
    int sem_id = atoi(argv[2]);
    int msg_id = atoi(argv[3]);

    Configurazione config;
    leggi_config(PATH_CONFIG_FILE, &config);

    MemoriaCondivisa *mem = (MemoriaCondivisa *)shmat(shm_id, NULL, 0);
    if (mem == (void *)-1)
    {
        ErrExit("Errore shmat nei nuovi_utenti");
    }

    printf("\n[NUOVI UTENTI] Inserimento di %d nuovi utenti in corso...\n", config.n_new_users);

    sem_wait(sem_id, SEM_MUTEX_SHM);
    int start_idx = mem->utenti_totali;
    mem->utenti_totali += config.n_new_users;
    sem_signal(sem_id, SEM_MUTEX_SHM);

    for (int i = 0; i < config.n_new_users; i++)
    {
        mem->componenti_gruppo[start_idx + i] = 1;
        mem->arrivati_in_cassa[start_idx + i] = 0;

        spawn(PATH_UTENTE, shm_id, sem_id, msg_id, start_idx + i);
        
        // Se no resp mensa lo fa iniziare il giorno dopo
        sem_signal(sem_id, SEM_INIZIO_GIORNO);
    }

    printf("[NUOVI UTENTI] %d utenti aggiunti! Ora gli utenti totali sono %d.\n\n",
           config.n_new_users, start_idx + config.n_new_users);

    shmdt(mem);
    return EXIT_SUCCESS;
}