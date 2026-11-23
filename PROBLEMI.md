# Problemi da risolvere prima della consegna

## Priorità 1 — Bloccanti o ad alto rischio

### 1. Gestione delle configurazioni non valide

`leggi_config` non inizializza la struttura `Configurazione`, non verifica che tutti i parametri obbligatori siano presenti e usa `atoi`/`atof` senza validare il formato.

Un file mancante, incompleto o errato può quindi lasciare valori casuali nella configurazione. Durante i test questo ha causato un tentativo di creare centinaia di migliaia di processi.

- File: `progetto-mensa/src/utils.c`
- Funzione: `leggi_config`
- Correzione: inizializzare la configurazione a zero, verificare ogni parametro obbligatorio, controllare intervalli e valori positivi, rifiutare valori non numerici.

Questo errore alla fine non credo valga la pena correggerlo: si introducono mille righe di codice per risolvere un qualcosa non così importante
### 2. Cleanup IPC in caso di errore

Il responsabile crea memoria condivisa, semafori e message queue prima di caricare il menu. Se il menu non viene trovato o si verifica un errore successivo, il processo termina senza rimuovere sempre le risorse IPC.

Questo lascia risorse residue nel sistema e può compromettere le esecuzioni successive.

- File: `progetto-mensa/src/resp_mensa.c`
- Funzioni coinvolte: `main`, `shared_memory_init`, `semafori_init`, `msgqueue_init`
- Correzione: introdurre una routine centralizzata di cleanup e usarla in ogni percorso di errore.

### 3. Percorsi relativi dipendenti dalla directory corrente

I percorsi come `../config/menu.txt` e `../bin/operatore` funzionano solo se il programma viene avviato dalla directory prevista. Avviando il responsabile dalla radice del repository il menu non viene trovato.

- File: `progetto-mensa/src/resp_mensa.c`
- File: `progetto-mensa/src/nuovi_utenti.c`
- Correzione: documentare chiaramente la directory obbligatoria di avvio oppure calcolare i percorsi a partire dalla posizione del progetto/passare i percorsi tramite argomenti.

### 4. `nuovi_utenti` usa una configurazione diversa dal responsabile

`nuovi_utenti` legge sempre:

```text
../config/config_timeout.conf
```

Se `resp_mensa` viene avviato con una configurazione personalizzata, `N_NEW_USERS` può non coincidere con quella della simulazione.

- File: `progetto-mensa/src/nuovi_utenti.c`
- Correzione consigliata: salvare `N_NEW_USERS` nella memoria condivisa durante l’inizializzazione e leggerlo da lì. Non rileggere una configurazione indipendente.

### 5. Limiti mancanti per gli utenti dinamici

L’aggiunta di nuovi utenti incrementa `utenti_totali` e usa gli array `componenti_gruppo` e `arrivati_in_cassa` senza verificare il limite `MAX_GRUPPI`.

Un numero eccessivo di utenti può quindi causare scritture oltre i limiti della memoria condivisa.

- File: `progetto-mensa/src/nuovi_utenti.c`
- File: `progetto-mensa/include/ipc.h`
- Correzione: verificare `start_idx + N_NEW_USERS <= MAX_GRUPPI` prima di modificare la memoria condivisa.

### 6. Possibili accessi fuori indice con configurazioni personalizzate

La configurazione non viene verificata rispetto ai limiti degli array a dimensione fissa. In particolare, se `NOF_USERS` è maggiore di `MAX_GRUPPI`, il ciclo di creazione dei gruppi in `resp_mensa` può usare un `id_gruppo_corrente` oltre i limiti di `componenti_gruppo` e `arrivati_in_cassa`. Lo stesso problema può verificarsi con `N_NEW_USERS` durante l’inserimento dinamico.

Anche configurazioni con valori negativi, zero o combinazioni incoerenti possono produrre divisioni per zero, indici casuali o dimensionamenti non validi.

- File: `progetto-mensa/src/resp_mensa.c`
- File: `progetto-mensa/src/nuovi_utenti.c`
- File: `progetto-mensa/src/utils.c`
- File: `progetto-mensa/include/ipc.h`
- Correzione: validare tutti i parametri prima di creare le risorse; imporre `0 <= NOF_USERS <= MAX_GRUPPI`, `0 <= N_NEW_USERS <= MAX_GRUPPI - NOF_USERS`, valori positivi per `MAX_USERS_PER_GROUP`, `AVG_REFILL_TIME`, postazioni e tempi; rifiutare la configurazione prima di allocare o indicizzare memoria.

## Priorità 2 — Non conformità funzionali alla consegna

### 7. Statistiche incomplete

La consegna richiede più informazioni di quelle attualmente raccolte e stampate. Mancano o non sono rappresentate correttamente:

- tempo medio di attesa per ciascuna stazione;
- tempo medio complessivo giornaliero e della simulazione;
- utenti non serviti medi al giorno;
- piatti distribuiti medi per categoria;
- piatti avanzati medi per categoria;
- numero medio di pause giornaliere;
- numero di operatori attivi medio/totale nella forma richiesta;
- statistiche complete nel CSV.

- File: `progetto-mensa/include/types.h`
- File: `progetto-mensa/src/statistiche.c`
- File: `progetto-mensa/src/resp_mensa.c`
- Correzione: estendere `stats`, aggiornare i contatori nei punti corretti e riportare tutte le medie sia sul terminale sia nel CSV.

### 8. Contatore degli operatori attivi incoerente dopo una pausa

Al rientro dalla pausa viene incrementato `operatori_attivi`, ma non viene aggiornato il contatore statistico `statistiche_day.num_operatori_attivi`.

- File: `progetto-mensa/src/supportOperatore.c`
- Funzione: `gestisci_pausa`
- Correzione: chiarire la semantica della statistica e aggiornarla in modo coerente quando l’operatore rientra o accede per la prima volta a una postazione.

### 9. Competizione degli operatori non modellata completamente

La consegna richiede che gli operatori competano per l’accesso alle postazioni. Attualmente i ruoli vengono assegnati direttamente dal responsabile e gli operatori non acquisiscono esplicitamente una risorsa di postazione all’inizio del turno.

- File: `progetto-mensa/src/utils.c`
- File: `progetto-mensa/src/operatore.c`
- Correzione: usare i semafori delle postazioni anche per l’accesso iniziale, oppure documentare formalmente la politica alternativa e assicurare che rispetti il comportamento richiesto.

### 10. Terminazione overload basata su una metrica non aggiornata

La terminazione overload usa `utenti_rinunciatari_coda`, ma la memoria condivisa contiene anche `utenti_in_coda`, che non viene aggiornato durante l’esecuzione.

Questo rende poco chiaro se la soglia rappresenti davvero il numero di utenti in attesa richiesto dalla consegna.

- File: `progetto-mensa/src/resp_mensa.c`
- File: `progetto-mensa/src/utente.c`
- File: `progetto-mensa/include/ipc.h`
- Correzione: aggiornare esplicitamente il numero di utenti in coda o definire e documentare una metrica equivalente.

### 11. Causa di terminazione non sempre esplicitata

La consegna richiede che l’output finale riporti la causa di terminazione. Il caso overload stampa un messaggio esplicito, mentre il caso timeout usa un messaggio generico di fine simulazione.

- File: `progetto-mensa/src/resp_mensa.c`
- Correzione: usare una variabile esplicita, ad esempio `causa_terminazione`, e stampare sempre `timeout` oppure `overload`.

### 12. `STOP_DURATION` non coerente con la specifica

La consegna descrive `STOP_DURATION` come durata in secondi. Il programma la scala invece usando `n_nano_secs`, cioè come minuti virtuali della simulazione.

- File: `progetto-mensa/src/communication_disorder.c`
- Correzione: definire chiaramente l’unità di misura e applicare la stessa interpretazione nella configurazione, nel codice e nella relazione.

## Priorità 3 — Correttezza concorrente e robustezza

### 13. Polling ripetuto con `IPC_NOWAIT`

Le funzioni di attesa usano cicli con `IPC_NOWAIT` e `usleep`. Non è busy waiting stretto, ma può essere contestato rispetto al requisito di evitare l’attesa attiva e introduce latenza dipendente dal valore scelto.

- File: `progetto-mensa/src/ipc.c`
- Funzioni: `attendi_in_coda_non_bloccante`, `attendi_messaggio_non_bloccante`
- Correzione: usare meccanismi bloccanti con gestione della terminazione, oppure motivare e documentare il polling.

### 14. Accessi concorrenti ai flag di stato

Campi come `mensa_aperta`, `sim_attiva` e `casse_bloccate` vengono letti e scritti da processi diversi; non tutti gli accessi sono protetti dallo stesso mutex.

- File: `progetto-mensa/src/resp_mensa.c`
- File: `progetto-mensa/src/operatore.c`
- File: `progetto-mensa/src/supportOperatore.c`
- Correzione: definire quali campi richiedono protezione e uniformare gli accessi sotto `SEM_MUTEX_SHM`.

### 15. Gestione incompleta degli errori di `fork`, `exec` e `wait`

Se la creazione o l’avvio di un figlio fallisce dopo che altri figli sono già stati creati, il responsabile termina senza una procedura generale di terminazione e cleanup.

Inoltre il risultato di `wait(NULL)` non viene verificato.

- File: `progetto-mensa/src/utils.c`
- File: `progetto-mensa/src/resp_mensa.c`
- Correzione: gestire il fallimento parziale, terminare i figli già avviati e controllare gli status di uscita.

### 16. Assenza di gestione dei segnali per terminazione e interruzioni

Un `SIGINT`, `SIGTERM` o errore esterno può lasciare figli e risorse IPC attivi.

- File principale: `progetto-mensa/src/resp_mensa.c`
- Correzione: installare handler appropriati e rendere il cleanup idempotente.

## Priorità 4 — Qualità della consegna

### 17. README non aggiornato

Il README contiene ancora una lista di lavori dichiarati “rimanenti”, tra cui operatori, terminazione, statistiche e parsing del menu. In una consegna finale questo fa apparire il progetto incompleto anche quando alcune funzioni sono state implementate.

- File: `README.md`
- Correzione: sostituire la lista con istruzioni di compilazione, avvio, configurazioni disponibili, test effettuati e limitazioni note.

### 18. Relazione non sufficientemente allineata al codice

La relazione dichiara una versione completa da 30 punti, ma deve descrivere con precisione:

- come viene passata la configurazione;
- come si avviano `communication_disorder` e `nuovi_utenti`;
- il formato del menu;
- le unità di misura dei tempi;
- il formato del CSV;
- la politica di assegnazione e pausa degli operatori;
- il criterio usato per l’overload;
- le statistiche effettivamente prodotte.

- File: `Relazione/relazione.tex`

### 19. CSV non completamente conforme alle statistiche richieste

Il CSV contiene solo una parte delle metriche richieste e, dopo più esecuzioni, può contenere intestazioni ripetute perché viene prodotto in una directory condivisa e il controllo dell’intestazione è basato solo sul giorno.

- File: `progetto-mensa/src/statistiche.c`
- Correzione: definire uno schema CSV completo e scrivere una sola intestazione per esecuzione.

### 20. Validazione insufficiente del menu

Il parser ignora silenziosamente righe malformate e limita il numero di piatti senza segnalare chiaramente il problema. La consegna consente di modificare il menu in sede d’esame, quindi gli errori devono essere espliciti.

- File: `progetto-mensa/src/utils.c`
- Funzione: `leggi_menu`
- Correzione: validare la sintassi, segnalare righe errate e rifiutare categorie insufficienti con messaggi chiari.

### 21. Parametri e campi non usati o con semantica ambigua

Sono presenti campi come `utenti_in_coda`, `tavoli_liberi` e `avanzati_dolce_caffe` che non vengono aggiornati in modo coerente con il loro significato.

- File: `progetto-mensa/include/ipc.h`
- File: `progetto-mensa/include/types.h`
- Correzione: usare realmente i campi, eliminarli se non servono oppure documentarne la semantica.

## Ordine consigliato di intervento

1. Validazione configurazione e cleanup su errore.
2. Correzione dei percorsi e passaggio di `N_NEW_USERS`.
3. Protezione dei limiti degli utenti dinamici.
4. Correzione della statistica degli operatori dopo le pause.
5. Completamento del modello delle statistiche.
6. Correzione della terminazione overload e della causa finale.
7. Verifica di `STOP_DURATION`, polling e accessi concorrenti.
8. Aggiornamento di README, relazione e formato CSV.
9. Nuovo test completo con timeout, overload, `communication_disorder` e `nuovi_utenti`.
