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
    if (argc < 5)
    {
        fprintf(stderr, "Uso: %s <shm_id> <sem_id>\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    // Leggiamo gli ID di memoria condivisa e semafori
    int shm_id = atoi(argv[1]);
    int sem_id = atoi(argv[2]);
    int msg_id = atoi(argv[3]);
    int id_gruppo = atoi(argv[4]);

    // 2. Attach alla memoria condivisa creata dal responsabile
    MemoriaCondivisa *mem = (MemoriaCondivisa *)shmat(shm_id, NULL, 0);
    if (mem == (void *)-1)
    {
        ErrExit("Errore shmat nel processo utente");
    }

    // Inizializziamo il random usando il PID per avere scelte diverse per ogni utente
    srand((unsigned int)(getpid() ^ time(NULL)));

    printf("[UTENTE %d] Entrato in mensa.\n", getpid());

    //Definizione TICKET utente
    int tipo_ticket = rand() % 100;
    if (tipo_ticket <= 79)
        tipo_ticket = UTENTE_W_TICKET;
    else
        tipo_ticket = UTENTE_WO_TICKET;

    

    // 3. Scelta del menu (Per ora casuale, poi leggerai da menu.txt)
    int vuole_primo = rand() % 2;   // 0 o 1
    int vuole_secondo = rand() % 2; // 0 o 1
    int vuole_caffe = rand() % 2; // 0 o 1
    // La consegna dice "almeno un primo, un secondo ed eventualmente il dolce-caffe"
    if (!vuole_primo && !vuole_secondo)
        vuole_primo = 1; // Assicuriamoci che prenda almeno qualcosa

    int piatti_presi = 0;

    // 4. Coda per i PRIMI
    if (vuole_primo)
    {
        // Decrementa i posti disponibili al bancone
        sem_wait(sem_id, SEM_STAZ_PRIMI);
        //Occupiamo la SHM per operare sulle porzioni primi
        sem_wait(sem_id, SEM_MUTEX_SHM);

        //Controlliamo che ci siano ancora porzioni disponibili
        if(mem->porzioni_primi_rimanenti > 0)
        {
            mem->porzioni_primi_rimanenti--;
            sem_signal(sem_id, SEM_MUTEX_SHM);
            printf("[UTENTE %d] Sta prendendo il PRIMO...\n", getpid());
            usleep(100000); // Finge di impiegarci del tempo
            piatti_presi++;
            //Porzione presa pk disponibile, liberiamo il posto al bancone
            sem_signal(sem_id, SEM_STAZ_PRIMI);
        }
        else
        {
            //Porzioni finite, liberiamo posto al bancone e la SHM
            sem_signal(sem_id, SEM_MUTEX_SHM);
            sem_signal(sem_id, SEM_STAZ_PRIMI);
            printf("[UTENTE %d] Porzioni esaurite per il PRIMO ... \n", getpid());
        }
    }

    // 5. Coda per i SECONDI
    if (vuole_secondo)
    {
        // Decrementa i posti disponibili al bancone
        sem_wait(sem_id, SEM_STAZ_SECONDI);
        //Occupiamo la SHM per operare sulle porzioni secondi
        sem_wait(sem_id, SEM_MUTEX_SHM);

        //Controlliamo che ci siano ancora porzioni disponibili
        if(mem->porzioni_secondi_rimanenti > 0)
        {
            mem->porzioni_secondi_rimanenti--;
            sem_signal(sem_id, SEM_MUTEX_SHM);
            printf("[UTENTE %d] Sta prendendo il SECONDO...\n", getpid());
            usleep(100000); // Finge di impiegarci del tempo
            piatti_presi++;
            //Porzione presa pk disponibile, liberiamo il posto al bancone
            sem_signal(sem_id, SEM_STAZ_SECONDI);
        }
        else
        {
            //Porzioni finite, liberiamo posto al bancone e la SHM
            sem_signal(sem_id, SEM_MUTEX_SHM);
            sem_signal(sem_id, SEM_STAZ_SECONDI);
            printf("[UTENTE %d] Porzioni esaurite per il SECONDO ... \n", getpid());
        }
    }

    if(vuole_caffe)
    {
        sem_wait(sem_id, SEM_STAZ_CAFFE);
        printf("[UTENTE %d] Sta prendendo il CAFFE'...\n", getpid());
        usleep(100000); // Finge di impiegarci del tempo
        piatti_presi++;
        sem_signal(sem_id, SEM_STAZ_CAFFE);
    }
    
    // Caso ESAURIMENTO SCORTE
    if(piatti_presi == 0)
    {
        sem_wait(sem_id, SEM_MUTEX_SHM);
        mem->utenti_non_serviti_tot++;
        mem->componenti_gruppo[id_gruppo]--;

        if(mem->arrivati_in_cassa[id_gruppo] == mem->componenti_gruppo[id_gruppo])
        {
            for(int i = 0; i < mem->componenti_gruppo[id_gruppo]; i++)
            {
                sem_signal(sem_id, SEM_GRUPPI_START + id_gruppo);
            }
        }

        sem_signal(sem_id, SEM_MUTEX_SHM);
        shmdt(mem);
        return EXIT_FAILURE;
    }

    // Controlllo componenti gruppo
    sem_wait(sem_id, SEM_MUTEX_SHM);
    mem->arrivati_in_cassa[id_gruppo]++;

    if(mem->componenti_gruppo[id_gruppo] > mem->arrivati_in_cassa[id_gruppo])
    {
        //Non sono l'ultimo, metto in attesa il semaforo del gruppo in attesa dell'ultimo componente
        sem_signal(sem_id, SEM_MUTEX_SHM);
        sem_wait(sem_id, SEM_GRUPPI_START + id_gruppo);
    }
    else
    {
        sem_signal(sem_id, SEM_MUTEX_SHM);
        
        //Sono l'ulitmo, libero tutti i componenti del gruppo (tranne me pk non mi sono mai messo in wait)
        for(int i = 0; i < mem->componenti_gruppo[id_gruppo] - 1; i++)
        {
            sem_signal(sem_id, SEM_GRUPPI_START + id_gruppo);
        }

    }

    // 6. Coda alla CASSA
    sem_wait(sem_id, SEM_STAZ_CASSA);
    printf("[UTENTE %d] È in cassa a pagare per %d piatti...\n", getpid(), piatti_presi);

    //Implementazione comunucazione con operatore cassa tramite coda di messaggi
    MsgCassa msg_da_inviare;
    msg_da_inviare.mtype = MSGQUEUE_REQUEST_TYPE;
    msg_da_inviare.pid_utente = getpid();
    msg_da_inviare.num_primi = vuole_primo;
    msg_da_inviare.num_secondi = vuole_secondo;
    msg_da_inviare.num_caffe = vuole_caffe;
    msg_da_inviare.id_gruppo = id_gruppo;
    msg_da_inviare.tipo_ticket = tipo_ticket;
    msgqueue_send(msg_id, &msg_da_inviare);

    //In attesa della ricevuta
    MsgCassa ricevuta;
    msgqueue_recv(msg_id, &ricevuta, msg_da_inviare.pid_utente);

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