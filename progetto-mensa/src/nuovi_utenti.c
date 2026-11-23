#include "../include/utils.h"
#include "../include/ipc.h"
#include <sys/shm.h>

#define PATH_UTENTE "../bin/utente"

int main(void)
{
    InfoIPC info;
    if (leggi_info_ipc(PATH_IPC_FILE, &info) == -1)
    {
        fprintf(stderr, "[NUOVI UTENTI] Errore: file di stato IPC non trovato. Avviare prima il responsabile mensa.\n");
        exit(EXIT_FAILURE);
    }

    MemoriaCondivisa *mem = (MemoriaCondivisa *)shmat(info.shm_id, NULL, 0);
    if (mem == (void *)-1)
    {
        ErrExit("[NUOVI UTENTI] Errore shmat");
    }

    sem_wait(info.sem_id, SEM_MUTEX_SHM);

    // 1. Verifica dello stato operativo del sistema
    if (!mem->sim_attiva || !mem->mensa_aperta)
    {
        sem_signal(info.sem_id, SEM_MUTEX_SHM);
        fprintf(stderr, "[NUOVI UTENTI] Operazione annullata: simulazione non attiva o mensa chiusa.\n");
        shmdt(mem);
        return EXIT_FAILURE;
    }

    int nuovi_utenti = mem->n_new_users;

    // 2. Validazione del numero di utenti configurato
    if (nuovi_utenti < 1)
    {
        sem_signal(info.sem_id, SEM_MUTEX_SHM);
        fprintf(stderr, "[NUOVI UTENTI] Errore: n_new_users (%d) deve essere maggiore di 0.\n", nuovi_utenti);
        shmdt(mem);
        return EXIT_FAILURE;
    }

    int start_idx = mem->utenti_totali;

    // 3. Controllo dei limiti statici immune da signed integer overflow
    if (start_idx < 0 || start_idx > MAX_GRUPPI || nuovi_utenti > MAX_GRUPPI - start_idx)
    {
        sem_signal(info.sem_id, SEM_MUTEX_SHM);
        fprintf(stderr, "[NUOVI UTENTI] Limite MAX_GRUPPI superato: richiesti %d utenti, posti disponibili: %d.\n",
                nuovi_utenti, MAX_GRUPPI - start_idx);
        shmdt(mem);
        return EXIT_FAILURE;
    }

    // 4. Prenotazione atomica degli slot e inizializzazione dei gruppi in sezione critica
    mem->utenti_totali += nuovi_utenti;
    for (int i = 0; i < nuovi_utenti; i++)
    {
        mem->componenti_gruppo[start_idx + i] = 1;
        mem->arrivati_in_cassa[start_idx + i] = 0;
    }

    sem_signal(info.sem_id, SEM_MUTEX_SHM);

    printf("\n[NUOVI UTENTI] Inserimento di %d nuovi utenti in corso...\n", nuovi_utenti);

    for (int i = 0; i < nuovi_utenti; i++)
    {
        spawn(PATH_UTENTE, info.shm_id, info.sem_id, info.msg_id, start_idx + i);
        
        // Sblocca immediatamente il nuovo processo utente per la giornata in corso
        sem_signal(info.sem_id, SEM_INIZIO_GIORNO);
    }

    printf("[NUOVI UTENTI] %d utenti aggiunti! Ora gli utenti totali sono %d.\n\n",
           nuovi_utenti, start_idx + nuovi_utenti);

    shmdt(mem);
    return EXIT_SUCCESS;
}