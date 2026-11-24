#include "../include/statistiche.h"

static float calcolaAttesaMedia(stats statistiche)
{
    unsigned int utenti_totali = statistiche.utenti_serviti + statistiche.utenti_non_serviti;
    if (utenti_totali == 0) {
        return 0.0f;
    }
    return statistiche.tempo_attesa_totale / (float)utenti_totali;
}

void stampaStats(stats statistiche, int giorno, int tipo)
{
    float attesa_media_utente = calcolaAttesaMedia(statistiche);

    printf("Utenza        | Serviti: %u - Non serviti: %u\n",
           statistiche.utenti_serviti, statistiche.utenti_non_serviti);
    printf("Tempistiche   | Attesa totale: %.2fs - Attesa media per utente: %.2fs\n",
           (double)statistiche.tempo_attesa_totale, (double)attesa_media_utente);
    printf("Erogazioni    | Primi: %u - Secondi/Contorni: %u - Caffè: %u\n",
           statistiche.tot_primo, statistiche.tot_secondo_contorno, statistiche.tot_dolce_caffe);
    printf("Avanzi        | Primi: %u - Secondi/Contorni: %u - Unità di caffè: %u\n",
           statistiche.avanzati_primo, statistiche.avanzati_secondo_contorno, statistiche.avanzati_dolce_caffe);
    printf("Personale     | Operatori attivi: %u - Pause totali effettuate: %u\n",
           statistiche.num_operatori_attivi, statistiche.tot_pause);
    printf("Dati fiscali  | Ricavo complessivo: %.2fEUR\n", (double)statistiche.ricavo);

    if (tipo == STATS_TOT && giorno > 0) {
        float media_ricavo = statistiche.ricavo / (float)giorno;
        float media_utenti = (float)statistiche.utenti_serviti / (float)giorno;

        printf("----------------------------------------------\n");
        printf("Medie Globali | Ricavo medio: %.2fEUR\n", (double)media_ricavo);
        printf("              | Affluenza media: %.2f utenti\n", (double)media_utenti);
    }
}

void creaStatsTotali(stats daily, stats *tot)
{
    tot->utenti_serviti += daily.utenti_serviti;
    tot->utenti_non_serviti += daily.utenti_non_serviti;
    tot->utenti_rinunciatari_coda += daily.utenti_rinunciatari_coda;

    tot->tot_primo += daily.tot_primo;
    tot->tot_secondo_contorno += daily.tot_secondo_contorno;
    tot->tot_dolce_caffe += daily.tot_dolce_caffe;

    tot->avanzati_primo += daily.avanzati_primo;
    tot->avanzati_secondo_contorno += daily.avanzati_secondo_contorno;
    tot->avanzati_dolce_caffe += daily.avanzati_dolce_caffe;

    // num_operatori_attivi NON va sommato giorno per giorno: viene impostato
    // con il numero di operatori distinti attivi nell'intera simulazione
    tot->tot_pause += daily.tot_pause;

    tot->ricavo += daily.ricavo;
    tot->tempo_attesa_totale += daily.tempo_attesa_totale;
}

void resetStats(stats *statistiche)
{
    memset(statistiche, 0, sizeof(stats));
}

void initCSV(const char *path)
{
    FILE *file = fopen(path, "w");
    if (file == NULL) {
        ErrExit("[STATISTICHE] errore inizializzazione file CSV");
    }

    fprintf(file,
            "Tipo,Giorno,Serviti,NonServiti,AttesaTotale(s),AttesaMedia(s),"
            "Primi,Secondi,Caffe,AvanziPrimi,AvanziSecondi,AvanziCaffe,"
            "OperatoriAttivi,Pause,Ricavo(EUR)\n");

    if (fclose(file) != 0) {
        ErrExit("[STATISTICHE] errore chiusura file CSV in init");
    }
}

void scriviStatsCSV(const char *path, stats statistiche, int giorno, int tipo)
{
    FILE *file = fopen(path, "a"); // modalità append
    if (file == NULL)
        ErrExit("[STATISTICHE] errore apertura del file CSV");

    float attesa_media_utente = calcolaAttesaMedia(statistiche);
    const char *label_tipo = (tipo == STATS_DAY) ? "Giornaliero" : "Totale";

    fprintf(file, "%s,%d,%u,%u,%.2f,%.2f,%u,%u,%u,%u,%u,%u,%u,%u,%.2f\n",
            label_tipo,
            giorno,
            statistiche.utenti_serviti,
            statistiche.utenti_non_serviti,
            (double)statistiche.tempo_attesa_totale,
            (double)attesa_media_utente,
            statistiche.tot_primo,
            statistiche.tot_secondo_contorno,
            statistiche.tot_dolce_caffe,
            statistiche.avanzati_primo,
            statistiche.avanzati_secondo_contorno,
            statistiche.avanzati_dolce_caffe,
            statistiche.num_operatori_attivi,
            statistiche.tot_pause,
            (double)statistiche.ricavo);

    if (fclose(file) != 0) {
        ErrExit("[STATISTICHE] errore chiusura file CSV");
    }
}