#include "../include/utils.h"
#include "../include/ipc.h"
#include <sys/shm.h>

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


    MemoriaCondivisa *mem = (MemoriaCondivisa *)shmat(shm_id, NULL, 0);
    if (mem == (void *)-1)
    {
        ErrExit("Errore shmat nei nuovi_utenti");
    }

    int nuovi_utenti = mem->n_new_users;

    printf("\n[NUOVI UTENTI] Inserimento di %d nuovi utenti in corso...\n", nuovi_utenti);

    if(nuovi_utenti < 1)
    {
        fprintf(stderr, "[NUOVI UTENTI] I nuovi utenti da inserire devono essere > 0, aggiornare il file di configurazione o sostituirlo\n");
        shmdt(mem);
        return EXIT_FAILURE;
    }

    sem_wait(sem_id, SEM_MUTEX_SHM);
    int start_idx = mem->utenti_totali;

    if(start_idx < 0 || start_idx > MAX_GRUPPI || nuovi_utenti > MAX_GRUPPI - start_idx)
    {
        fprintf(stderr, "[NUOVI UTENTI] Limite MAX_GRUPPI superato: richiesti %d utenti, posti disponibili: %d\n", nuovi_utenti, MAX_GRUPPI - start_idx);
        sem_signal(sem_id, SEM_MUTEX_SHM);
        shmdt(mem);
        return EXIT_FAILURE;
    }

    mem->utenti_totali += nuovi_utenti;
    sem_signal(sem_id, SEM_MUTEX_SHM);

    for (int i = 0; i < nuovi_utenti; i++)
    {
        mem->componenti_gruppo[start_idx + i] = 1;
        mem->arrivati_in_cassa[start_idx + i] = 0;

        spawn(PATH_UTENTE, shm_id, sem_id, msg_id, start_idx + i);
        
        // Se no resp mensa lo fa iniziare il giorno dopo
        sem_signal(sem_id, SEM_INIZIO_GIORNO);
    }

    printf("[NUOVI UTENTI] %d utenti aggiunti! Ora gli utenti totali sono %d.\n\n",
           nuovi_utenti, start_idx + nuovi_utenti);

    shmdt(mem);
    return EXIT_SUCCESS;
}