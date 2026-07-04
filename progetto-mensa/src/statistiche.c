#include "../include/statistiche.h"

void stampaStats(stats statistiche, int giorno, int tipo){
    
    float attesa_media_utente = 0.0f;
    if (statistiche.utenti_serviti > 0) {
        attesa_media_utente = statistiche.tempo_attesa_totale / (float)statistiche.utenti_serviti;
    }
    // ho provato in versione più informare, ma schematica in questo modo rende meglio
    // forse sarebbe da creare una funzione che formatti i secondi: non ha molto senso mostrare tipo 11134 secondi
    printf("Utenza        | Serviti: %u - Non serviti: %u\n", statistiche.utenti_serviti, statistiche.utenti_non_serviti);
    printf("Tempistiche   | Attesa totale: %.2fs - Attesa media per utente: %.2fs\n", statistiche.tempo_attesa_totale, attesa_media_utente);
    printf("Erogazioni    | Primi: %u - Secondi/Contorni: %u - Caffè: %u\n", statistiche.tot_primo, statistiche.tot_secondo_contorno, statistiche.tot_dolce_caffe);
    printf("Avanzi        | Primi: %u - Secondi/Contorni: %u - Unità di caffè: %u\n", statistiche.avanzati_primo, statistiche.avanzati_secondo_contorno, statistiche.avanzati_dolce_caffe);
    printf("Personale     | Operatori attivi: %u - Pause totali effettuate: %u\n", statistiche.num_operatori_attivi, statistiche.tot_pause);
    printf("Dati fiscali  | Ricavo complessivo: %.2fEUR\n", statistiche.ricavo);

    if (tipo == STATS_TOT && giorno > 0) {
        float media_ricavo = statistiche.ricavo / (float)giorno;
        float media_utenti = (float)statistiche.utenti_serviti / (float)giorno;

        printf("----------------------------------------------\n");
        printf("Medie Globali | Ricavo medio: %.2fEUR\n", media_ricavo);
        printf("              | Affluenza media: %.2f utenti\n", media_utenti);
    }
    
    //printf("==============================================\n");
}
void creaStatsTotali(stats daily, stats* tot) {
    tot->utenti_serviti += daily.utenti_serviti;
    tot->utenti_non_serviti += daily.utenti_non_serviti;
    
    tot->tot_primo += daily.tot_primo;
    tot->tot_secondo_contorno += daily.tot_secondo_contorno;
    tot->tot_dolce_caffe += daily.tot_dolce_caffe;
    
    tot->avanzati_primo += daily.avanzati_primo;
    tot->avanzati_secondo_contorno += daily.avanzati_secondo_contorno;
    tot->avanzati_dolce_caffe += daily.avanzati_dolce_caffe;
    
    tot->num_operatori_attivi += daily.num_operatori_attivi;
    tot->tot_pause += daily.tot_pause;
    
    tot->ricavo += daily.ricavo;
    tot->tempo_attesa_totale += daily.tempo_attesa_totale;
}
void resetStats(stats* statistiche) {
    memset(statistiche, 0, sizeof(stats));
}