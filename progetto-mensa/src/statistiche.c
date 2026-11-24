#include "../include/statistiche.h"

static float calcolaAttesaMedia(stats statistiche)
{
    unsigned int utenti_totali = statistiche.utenti_serviti + statistiche.utenti_non_serviti;
    if (utenti_totali == 0) {
        return 0.0f;
    }
    return statistiche.tempo_attesa_totale / (float)utenti_totali;
}

static float calcolaAttesaMediaStazione(stats statistiche, TipoStazione staz)
{
    if (statistiche.utenti_stazione[staz] == 0) {
        return 0.0f;
    }
    return statistiche.tempo_attesa_stazione[staz] / (float)statistiche.utenti_stazione[staz];
}

void stampaStats(stats statistiche, int giorno, int tipo)
{
    unsigned int piatti_tot = statistiche.tot_primo + statistiche.tot_secondo_contorno + statistiche.tot_dolce_caffe;
    unsigned int avanzati_tot = statistiche.avanzati_primo + statistiche.avanzati_secondo_contorno + statistiche.avanzati_dolce_caffe;

    float attesa_media = calcolaAttesaMedia(statistiche);
    float attesa_primi = calcolaAttesaMediaStazione(statistiche, STAZIONE_PRIMI);
    float attesa_secondi = calcolaAttesaMediaStazione(statistiche, STAZIONE_SECONDI);
    float attesa_caffe = calcolaAttesaMediaStazione(statistiche, STAZIONE_CAFFE);
    float attesa_cassa = calcolaAttesaMediaStazione(statistiche, STAZIONE_CASSA);

    if (tipo == STATS_DAY) {
        printf("\n=== STATISTICHE GIORNO %d ===\n", giorno);
    } else {
        printf("\n=== STATISTICHE TOTALI SIMULAZIONE (giorni: %d) ===\n", giorno);
    }

    printf("Utenza        | Serviti: %u - Non serviti: %u\n",
           statistiche.utenti_serviti, statistiche.utenti_non_serviti);
    printf("Attesa        | Totale: %.2fs - Media complessiva: %.2fs\n",
           (double)statistiche.tempo_attesa_totale, (double)attesa_media);
    printf("Attesa Staz.  | Primi: %.2fs - Secondi: %.2fs - Caffe: %.2fs - Cassa: %.2fs\n",
           (double)attesa_primi, (double)attesa_secondi,
           (double)attesa_caffe, (double)attesa_cassa);
    printf("Erogazioni    | Totale: %u (Primi: %u - Secondi/Contorni: %u - Dolce/Caffe: %u)\n",
           piatti_tot, statistiche.tot_primo,
           statistiche.tot_secondo_contorno, statistiche.tot_dolce_caffe);
    printf("Avanzi        | Totale: %u (Primi: %u - Secondi/Contorni: %u - Dolce/Caffe: %u)\n",
           avanzati_tot, statistiche.avanzati_primo,
           statistiche.avanzati_secondo_contorno, statistiche.avanzati_dolce_caffe);
    printf("Personale     | Operatori attivi: %u - Pause effettuate: %u\n",
           statistiche.num_operatori_attivi, statistiche.tot_pause);
    printf("Dati fiscali  | Ricavo: %.2f EUR\n", (double)statistiche.ricavo);

    if (tipo == STATS_TOT && giorno > 0) {
        float g = (float)giorno;
        printf("--------------------------------------------------------------\n");
        printf("Medie/Giorno  | Serviti: %.2f - Non serviti: %.2f\n",
               (double)((float)statistiche.utenti_serviti / g),
               (double)((float)statistiche.utenti_non_serviti / g));
        printf("              | Piatti distribuiti: %.2f (Primi: %.2f - Secondi: %.2f - Caffe: %.2f)\n",
               (double)((float)piatti_tot / g),
               (double)((float)statistiche.tot_primo / g),
               (double)((float)statistiche.tot_secondo_contorno / g),
               (double)((float)statistiche.tot_dolce_caffe / g));
        printf("              | Piatti avanzati: %.2f (Primi: %.2f - Secondi: %.2f - Caffe: %.2f)\n",
               (double)((float)avanzati_tot / g),
               (double)((float)statistiche.avanzati_primo / g),
               (double)((float)statistiche.avanzati_secondo_contorno / g),
               (double)((float)statistiche.avanzati_dolce_caffe / g));
        printf("              | Pause medie: %.2f - Ricavo medio: %.2f EUR\n",
               (double)((float)statistiche.tot_pause / g),
               (double)(statistiche.ricavo / g));
    }
    printf("==============================================================\n");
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

    tot->tot_pause += daily.tot_pause;

    tot->ricavo += daily.ricavo;
    tot->tempo_attesa_totale += daily.tempo_attesa_totale;

    for (int s = 0; s < NUM_STAZIONI; s++) {
        tot->tempo_attesa_stazione[s] += daily.tempo_attesa_stazione[s];
        tot->utenti_stazione[s] += daily.utenti_stazione[s];
    }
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
            "Tipo,Giorno,"
            "Serviti,NonServiti,MediaServitiGiorno,MediaNonServitiGiorno,"
            "PiattiDistribuitiTot,Primi,Secondi,Caffe,"
            "MediaPiattiDistribuitiTot,MediaPrimi,MediaSecondi,MediaCaffe,"
            "AvanziTot,AvanziPrimi,AvanziSecondi,AvanziCaffe,"
            "MediaAvanziTot,MediaAvanziPrimi,MediaAvanziSecondi,MediaAvanziCaffe,"
            "AttesaTotale(s),AttesaMedia(s),"
            "AttesaMediaPrimi(s),AttesaMediaSecondi(s),AttesaMediaCaffe(s),AttesaMediaCassa(s),"
            "OperatoriAttivi,Pause,MediaPauseGiorno,"
            "Ricavo(EUR),MediaRicavoGiorno(EUR)\n");

    if (fclose(file) != 0) {
        ErrExit("[STATISTICHE] errore chiusura file CSV in init");
    }
}

void scriviStatsCSV(const char *path, stats statistiche, int giorno, int tipo)
{
    FILE *file = fopen(path, "a");
    if (file == NULL) {
        ErrExit("[STATISTICHE] errore apertura del file CSV");
    }

    unsigned int piatti_tot = statistiche.tot_primo +
                              statistiche.tot_secondo_contorno +
                              statistiche.tot_dolce_caffe;
    unsigned int avanzati_tot = statistiche.avanzati_primo +
                                statistiche.avanzati_secondo_contorno +
                                statistiche.avanzati_dolce_caffe;

    float divisore = (tipo == STATS_DAY) ? 1.0f : (float)giorno;
    float media_serviti = (divisore > 0.0f) ? (float)statistiche.utenti_serviti / divisore : 0.0f;
    float media_non_serviti = (divisore > 0.0f) ? (float)statistiche.utenti_non_serviti / divisore : 0.0f;
    float media_piatti_tot = (divisore > 0.0f) ? (float)piatti_tot / divisore : 0.0f;
    float media_primi = (divisore > 0.0f) ? (float)statistiche.tot_primo / divisore : 0.0f;
    float media_secondi = (divisore > 0.0f) ? (float)statistiche.tot_secondo_contorno / divisore : 0.0f;
    float media_caffe = (divisore > 0.0f) ? (float)statistiche.tot_dolce_caffe / divisore : 0.0f;
    float media_avanzi_tot = (divisore > 0.0f) ? (float)avanzati_tot / divisore : 0.0f;
    float media_avanzi_primi = (divisore > 0.0f) ? (float)statistiche.avanzati_primo / divisore : 0.0f;
    float media_avanzi_secondi = (divisore > 0.0f) ? (float)statistiche.avanzati_secondo_contorno / divisore : 0.0f;
    float media_avanzi_caffe = (divisore > 0.0f) ? (float)statistiche.avanzati_dolce_caffe / divisore : 0.0f;
    float media_pause = (divisore > 0.0f) ? (float)statistiche.tot_pause / divisore : 0.0f;
    float media_ricavo = (divisore > 0.0f) ? statistiche.ricavo / divisore : 0.0f;

    float attesa_media = calcolaAttesaMedia(statistiche);
    float attesa_primi = calcolaAttesaMediaStazione(statistiche, STAZIONE_PRIMI);
    float attesa_secondi = calcolaAttesaMediaStazione(statistiche, STAZIONE_SECONDI);
    float attesa_caffe = calcolaAttesaMediaStazione(statistiche, STAZIONE_CAFFE);
    float attesa_cassa = calcolaAttesaMediaStazione(statistiche, STAZIONE_CASSA);

    const char *label_tipo = (tipo == STATS_DAY) ? "Giornaliero" : "Totale";

    fprintf(file,
            "%s,%d,"
            "%u,%u,%.2f,%.2f,"
            "%u,%u,%u,%u,"
            "%.2f,%.2f,%.2f,%.2f,"
            "%u,%u,%u,%u,"
            "%.2f,%.2f,%.2f,%.2f,"
            "%.2f,%.2f,"
            "%.2f,%.2f,%.2f,%.2f,"
            "%u,%u,%.2f,"
            "%.2f,%.2f\n",
            label_tipo, giorno,
            statistiche.utenti_serviti, statistiche.utenti_non_serviti,
            (double)media_serviti, (double)media_non_serviti,
            piatti_tot, statistiche.tot_primo,
            statistiche.tot_secondo_contorno, statistiche.tot_dolce_caffe,
            (double)media_piatti_tot, (double)media_primi,
            (double)media_secondi, (double)media_caffe,
            avanzati_tot, statistiche.avanzati_primo,
            statistiche.avanzati_secondo_contorno, statistiche.avanzati_dolce_caffe,
            (double)media_avanzi_tot, (double)media_avanzi_primi,
            (double)media_avanzi_secondi, (double)media_avanzi_caffe,
            (double)statistiche.tempo_attesa_totale, (double)attesa_media,
            (double)attesa_primi, (double)attesa_secondi,
            (double)attesa_caffe, (double)attesa_cassa,
            statistiche.num_operatori_attivi, statistiche.tot_pause,
            (double)media_pause,
            (double)statistiche.ricavo, (double)media_ricavo);

    if (fclose(file) != 0) {
        ErrExit("[STATISTICHE] errore chiusura file CSV");
    }
}