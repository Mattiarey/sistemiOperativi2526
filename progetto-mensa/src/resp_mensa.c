// File per il responsabile mensa
// si chiama così però alla fine è il main
#include <stdio.h>
#include <stdlib.h>
//#include "../include/config.h"
#include "../include/utils.h"

#define N_PAR 1

int main(int argc, char *argv[])
{

    if (argc != N_PAR)
    {
        // WIP
        fprintf(stderr, "Uso: %s WIPWIPWIPWIPWIPWIPWIP\n", argv[0]);
        return 1;
    }
    // leggere i file config
    Configurazione configurino;
    char* nomeConfig = "../config/config_timeout.conf";
    leggi_config(nomeConfig, &configurino);

    // creare i processi figli
    // tanti operatore e operatore_cassa come NOF_WORKERS
    // tanti utenti come NOF_USERS
    // le stazioni di distribuzione

    // inizializzazione cassieri - operatori - utenti (serve un check)(msg q?)
    // start simulazione
    // SIM_DURATION giorni - ogni minuto della simulazione sono N_NANO_SECS nanosecondi IRL
    // stampa statistiche giornaliere


    // terminazione
    // stampe statistiche finali
}