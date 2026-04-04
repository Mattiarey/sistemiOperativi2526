// File per il responsabile mensa
// si chiama così però alla fine è il main
#include <stdio.h>
#include <stdlib.h>
#include "../include/config.h"

#define N_PAR 1

int main(int argc, char *argv[])
{

    if (argc != N_PAR)
    {
        fprintf(stderr, "Uso: %s <csv_file> <start_city> <output_file>\n", argv[0]);
        return 1;
    }
    // leggere i file config

    // creare i processi figli

    // terminazione

}