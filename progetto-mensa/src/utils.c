#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../include/utils.h"
#include "../include/types.h"

void leggi_config(const char *nome, Configurazione *config){

    FILE *file = fopen(nome, "r");
    if(file == NULL){
        ErrExit("Impossibile aprire il file di configurazione");
    }
    // creare lookup table per associare velocemente i dati alla struct
    
}