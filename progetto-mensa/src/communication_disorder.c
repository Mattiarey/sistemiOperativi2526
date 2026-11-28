#include "../include/utils.h"
#include "../include/ipc.h"
#include <time.h>
#include <errno.h>
#include <sys/shm.h>

int main(void)
{
    InfoIPC info;
    if (leggi_info_ipc(PATH_IPC_FILE, &info) == -1)
    {
        fprintf(stderr, "[DISORDER] Errore: file IPC non trovato. Assicurarsi che la simulazione sia avviata.\n");
        exit(EXIT_FAILURE);
    }

    MemoriaCondivisa *mem = (MemoriaCondivisa *)shmat(info.shm_id, NULL, 0);
    if (mem == (void *)-1)
    {
        ErrExit("[DISORDER] Errore shmat nel communication disorder");
    }

    sem_wait(info.sem_id, SEM_MUTEX_SHM);
    if (!mem->sim_attiva || !mem->mensa_aperta)
    {
        sem_signal(info.sem_id, SEM_MUTEX_SHM);
        fprintf(stderr, "[DISORDER] Operazione annullata: simulazione non attiva o mensa chiusa.\n");
        shmdt(mem);
        return EXIT_FAILURE;
    }

    mem->casse_bloccate++;
    int durata_sec = mem->stop_duration;
    long long scala_ns = mem->n_nano_secs;
    sem_signal(info.sem_id, SEM_MUTEX_SHM);

    printf("\n[DISORDER] INTERRUZIONE SISTEMA DI PAGAMENTO AVVIATA\n");
    printf("[DISORDER] Casse bloccate per %d secondi virtuali!\n", durata_sec);

    long long durata_ns = (long long)durata_sec * (scala_ns / 60);
    struct timespec tempo, rimanente;
    tempo.tv_sec = (time_t)(durata_ns / 1000000000LL);
    tempo.tv_nsec = (long)(durata_ns % 1000000000LL);

    while (nanosleep(&tempo, &rimanente) == -1)
    {
        if (errno == EINTR)
        {
            tempo = rimanente;
        }
        else
        {
            shmdt(mem);
            ErrExit("[DISORDER] Errore durante nanosleep");
        }
    }

    if (mem->sim_attiva)
    {
        sem_wait(info.sem_id, SEM_MUTEX_SHM);
        if (mem->sim_attiva && mem->casse_bloccate > 0)
        {
            mem->casse_bloccate--;
        }
        sem_signal(info.sem_id, SEM_MUTEX_SHM);
        printf("[DISORDER] Sistema ripristinato! Le casse riprendono a funzionare.\n\n");
    }
    else
    {
        printf("[DISORDER] Simulazione terminata durante l'interruzione. Uscita.\n\n");
    }

    shmdt(mem);
    return EXIT_SUCCESS;
}