# sistemiOperativi2526


## Cose da fare prima di partire
Il makefile usando il comando make deve solamente 

## Cose importanti
In questo progetto pare molto importante usare le macro.
Trovo che in vista dell'esame sia importante capire esattamente cosa fa ogni parametro di funzioni tipo shmget, shmat: in se per se non sono strani, però hanno macro particolari.
Ricordarsi che cambia tra usare la macro ErrExit, perror e un altro che mi sono scordato pure ora.

Per scrivere tutto l'output su di un file fare semplicemente ./resp_mensa 2>1& | tee output.txt

### Macro usate
- In generale: esiste la macro *ErrExit("str")* che crea un errore usando stderr e errno

- Nel file utils.c: esiste una macro per definire quanti elementi ha la mappa (ricordarsi di modificarla in caso si dovesse aggiungere un altro elemento)



## Lavoro Svolto (Infrastruttura di Base)

* **Configurazione Dinamica:** È stata implementata con successo la lettura dei parametri a tempo di esecuzione tramite un file di configurazione `config_timeout.conf`.
* **Gestione IPC:** Le risorse fondamentali sono state strutturate correttamente. Il progetto utilizza memoria condivisa, semafori e code di messaggi per il coordinamento.
* **Modularità e Creazione Processi:** Il codice è stato suddiviso in moduli distinti. Il responsabile mensa genera i processi figli avvalendosi della famiglia di chiamate di sistema `execve`.
* **Sincronizzazione Ottimizzata:** Sono state scritte funzioni wrapper per le operazioni sui semafori, prevenendo esplicitamente l'attesa attiva.
* **Caso Esaurimento Scorte:** l'utente non termina più bruscamente ma prova con le alternative della stessa categoria (primi o secondi)
* **Rifornimento Mensa:** aggiunta la logica di inizializzazione e di "refill" periodico delle porzioni per le stazioni dei primi e dei secondi piatti.
* **Gestione Overload:** chiusura della simulazione se ci sono ancora utenti attivi alla fine di un giorno
* **Casssiere:** implementato il ruolo cassiere in operatore



## Mappa delle Attività Rimanenti (To-Do List)

### 1. Processi Operatore e Cassiere (`operatore.c`)
* Implementare la competizione degli operatori all'inizio del turno per l'assegnazione alle postazioni.
* Applicare i tempi di servizio casuali basati sui parametri medi (`AVG_SRVC_PRIMI`, `AVG_SRVC_MAIN_COURSE`, `AVG_SRVC_COFFEE`, `AVG_SRVC_CASSA`).
* Gestire le pause degli operatori, assicurando che nessuna stazione rimanga completamente sguarnita e limitando le interruzioni al parametro `NOF_PAUSE`.
* Codificare la logica di ricezione messaggi e calcolo dei pagamenti per il processo cassiere.

### 2. Processo Responsabile Mensa (`resp_mensa.c`)
* **Correzione Avvio:** Revisionare il ciclo di generazione dei worker per assegnare il corretto totale di processi (`NOF_WORKERS`) alle mansioni appropriate.
* **Condizioni di Terminazione:** Implementare la chiusura della simulazione per raggiungimento del timeout (`SIM_DURATION`) oppure per sovraccarico della struttura (`OVERLOAD_THRESHOLD`).
* **Statistiche e Pulizia:** Aggregare e stampare a schermo le statistiche a fine giornata e a fine simulazione. Assicurare la rigorosa deallocazione delle risorse IPC.

### 3. Processo Utente (`utente.c`)
* Integrare la lettura e il parsing del file di testo `menu.txt` per determinare i piatti da ordinare.

### 4. Estensioni per la Versione Completa (Opzionali)
* Distinguere logicamente gli utenti forniti di ticket (che hanno diritto a sconti e seguono una coda prioritaria) dagli utenti sprovvisti di ticket.
* Sviluppare un processo lanciabile da riga di comando per indurre un malfunzionamento alla cassa (`communication_disorder`).
* Permettere l'inserimento dinamico di `N_NEW_USERS` utenti durante la simulazione.
* Salvare sistematicamente l'output delle statistiche in un file in formato `.csv`.


# COSE DA FARE PRIMA DI CONSEGNARE
1. Controllare che tutte le variabili create dentro ai file header vengano usate (stessa cosa per gli include)
2. Fare in modo che i commenti non sembrino fatti dall'ia
3. Riscrivere il codice in modo che sia ordinato, che le funzioni siano corte e che non siano una merda
4. Capire perfettamente cosa fanno tutte quelle funzioni strane di libreria
5. Check finale per vedere se tutte le cose che abbiamo semplificato comunque rispondano ai requisiti della consegna.
6. Credo sia necessario controllare che vada bene avere un singolo contatore per i primi, secondi e dolci. In quanto tipi diversi di primi potrebbero aver bisogno di contatori diversi

# COSE DA METTERE IN RELAZIONE (scelte)
* **Gestione Dolci/Caffè:** Abbiamo gestito i dolci e il caffè come una categoria singola e non come due separate, pertanto hanno lo stesso prezzo (motivazione per relazione: in consegna non è specificato)


### Appunti interessanti capiti durante la realizzazione del progetto
Giustamente se crei un altro processo gli verrà assegnata un'altra area di memoria (credo proprio con la memoria virtuale), quindi se per esempio provi a passare a operatore un puntatore che in resp_mensa funziona al 100% ci sarà un segfault in operatore. 