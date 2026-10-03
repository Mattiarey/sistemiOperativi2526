#include "../include/utils.h"
#include "../include/ipc.h"
#include <time.h>
#include <sys/shm.h>

int main(int argc, char *argv[])
{
    // Bisogna passargli ID da terminale
    if (argc != 3)
    {
        fprintf(stderr, "Uso: %s <shm_id> <sem_id>\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    int shm_id = atoi(argv[1]);
    int sem_id = atoi(argv[2]);

    // Attach alla memoria condivisa esistente
    
    // Capire bene come funziona shmat
    // Da quel che ho capito restituisce un puntatore all'area di memoria passata
    MemoriaCondivisa *mem = (MemoriaCondivisa *)shmat(shm_id, NULL, 0);
    
    if (mem == (void *)-1)
    {
        ErrExit("Errore shmat nel communication disorder");
    }

    printf("\n[DISORDER] INTERRUZIONE SISTEMA DI PAGAMENTO AVVIATA\n");

    // Blocco casse
    sem_wait(sem_id, SEM_MUTEX_SHM);
    mem->casse_bloccate = 1;
    sem_signal(sem_id, SEM_MUTEX_SHM);

    printf("[DISORDER] Casse bloccate per %d secondi virtuali!\n", mem->stop_duration);

    // Aspetto il tempo di STOP_DURATION scalato sui nanosecondi
    long long durata_ns = (long long)mem->stop_duration * mem->n_nano_secs;
    struct timespec tempo;
    tempo.tv_sec = durata_ns / 1000000000LL;
    tempo.tv_nsec = durata_ns % 1000000000LL;
    nanosleep(&tempo, NULL);

    // Sblocco casse
    sem_wait(sem_id, SEM_MUTEX_SHM);
    mem->casse_bloccate = 0;
    sem_signal(sem_id, SEM_MUTEX_SHM);

    printf("[DISORDER] Sistema ripristinato! Le casse riprendono a funzionare.\n\n");

    shmdt(mem);
    return EXIT_SUCCESS;
}