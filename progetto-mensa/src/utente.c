#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>
#include <sys/shm.h>
#include "../include/utils.h"
#include "../include/types.h"
#include "../include/ipc.h"

int main(int argc, char *argv[])
{
    // 1. Controllo degli argomenti passati dalla execve
    if (argc < 3)
    {
        fprintf(stderr, "Uso: %s <shm_id> <sem_id>\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    // Leggiamo gli ID di memoria condivisa e semafori
    int shm_id = atoi(argv[1]);
    int sem_id = atoi(argv[2]);

    // 2. Attach alla memoria condivisa creata dal responsabile
    MemoriaCondivisa *mem = (MemoriaCondivisa *)shmat(shm_id, NULL, 0);
    if (mem == (void *)-1)
    {
        ErrExit("Errore shmat nel processo utente");
    }

    // Inizializziamo il random usando il PID per avere scelte diverse per ogni utente
    srand((unsigned int)(getpid() ^ time(NULL)));

    printf("[UTENTE %d] Entrato in mensa.\n", getpid());

    // 3. Scelta del menu (Per ora casuale, poi leggerai da menu.txt)
    int vuole_primo = rand() % 2;   // 0 o 1
    int vuole_secondo = rand() % 2; // 0 o 1
    // La consegna dice "almeno un primo, un secondo ed eventualmente il dolce-caffe"
    if (!vuole_primo && !vuole_secondo)
        vuole_primo = 1; // Assicuriamoci che prenda almeno qualcosa

    int piatti_presi = 0;

    // 4. Coda per i PRIMI
    if (vuole_primo)
    {
        // sem_wait decrementa i posti disponibili al bancone
        sem_wait(sem_id, SEM_STAZ_PRIMI);
        printf("[UTENTE %d] Sta prendendo il PRIMO...\n", getpid());
        usleep(100000); // Finge di impiegarci del tempo
        piatti_presi++;
        // sem_signal libera il posto al bancone
        sem_signal(sem_id, SEM_STAZ_PRIMI);
    }

    // 5. Coda per i SECONDI
    if (vuole_secondo)
    {
        sem_wait(sem_id, SEM_STAZ_SECONDI);
        printf("[UTENTE %d] Sta prendendo il SECONDO...\n", getpid());
        usleep(100000);
        piatti_presi++;
        sem_signal(sem_id, SEM_STAZ_SECONDI);
    }

    // 6. Coda alla CASSA
    sem_wait(sem_id, SEM_STAZ_CASSA);
    printf("[UTENTE %d] È in cassa a pagare per %d piatti...\n", getpid(), piatti_presi);
    usleep(100000); // Simuliamo il pagamento
    sem_signal(sem_id, SEM_STAZ_CASSA);

    // 7. Trova un TAVOLO e mangia
    sem_wait(sem_id, SEM_TAVOLI); // Occupa 1 posto a sedere
    printf("[UTENTE %d] Si è seduto a mangiare!\n", getpid());

    // Mangia per un tempo proporzionale ai piatti (100ms a piatto in questa simulazione)
    usleep((unsigned int)(100000 * piatti_presi));

    printf("[UTENTE %d] Ha finito. Libera il tavolo e va via.\n", getpid());
    sem_signal(sem_id, SEM_TAVOLI); // Libera il posto a sedere

    // 8. Detach dalla memoria condivisa e fine
    shmdt(mem);
    return EXIT_SUCCESS;
}