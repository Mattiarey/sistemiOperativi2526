# sistemiOperativi2526


## Cose da fare prima di partire
Il makefile usando il comando make deve solamente 

## Cose importanti
In questo progetto pare molto importante usare le macro.
Trovo che in vista dell'esame sia importante capire esattamente cosa fa ogni parametro di funzioni tipo shmget, shmat: in se per se non sono strani, però hanno macro particolari.
Ricordarsi che cambia tra usare la macro ErrExit, perror e un altro che mi sono scordato pure ora.

### Macro usate
- In generale: esiste la macro *ErrExit("str")* che crea un errore usando stderr e errno

- Nel file utils.c: esiste una macro per definire quanti elementi ha la mappa (ricordarsi di modificarla in caso si dovesse aggiungere un altro elemento)