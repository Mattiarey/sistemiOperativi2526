#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#include "../include/utils.h"
#include "../include/types.h"

#define NUM_PARAMETRI_MAPPA 6

void leggi_config(const char *nome, Configurazione *config)
{

    FILE *file = fopen(nome, "r");
    if (file == NULL)
    {
        ErrExit("Impossibile aprire il file di configurazione");
    }
    // creare lookup table per associare velocemente i dati alla struct

    MappaConfig mappa[] = {
        {"SIM_DURATION", &config->sim_duration, TYPE_INT},
        {"N_NANO_SECS", &config->n_nano_secs, TYPE_INT},
        {"NOF_WORKERS", &config->nof_workers, TYPE_INT},
        {"NOF_USERS", &config->nof_users, TYPE_INT},
        {"PRICE_PRIMI", &config->price_primi, TYPE_FLOAT},
        {"PRICE_SECONDI", &config->price_secondi, TYPE_FLOAT},
    };

    char riga[256], chiave[128], valore[128];
    while(fgets(riga, sizeof(riga), file)!= NULL){

        // si skippa la riga vuota
        if(riga[0] == '\n' || riga[0] == '#') continue;

        // se sscanf riempie sia chiave che valore
        if(sscanf(riga, "%127[^=]=%127[^\n]", chiave, valore) == 2){
            bool trovato = false;

            for (size_t i = 0; i < NUM_PARAMETRI_MAPPA; i++)
            {
                if(strcmp(chiave, mappa[i].chiave) == 0){

                    if(mappa[i].tipo == TYPE_INT)
                        *((int *)mappa[i].indirizzo_variabile) = atoi(valore);
                    else if (mappa[i].tipo == TYPE_FLOAT)
                        *((float *)mappa[i].indirizzo_variabile) = (float)atof(valore);

                    trovato = true;
                    break;
                }
            }
            if(!trovato){
                fprintf(stderr, "Warning: parametro sconosciuto: '%s'\n", chiave);
            }
        }
    }
    fclose(file);
}