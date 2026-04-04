#ifndef CONFIG_H
#define CONFIG_H

// Questa struct è al 100% da rifare, troppa roba dio madonna, ma per ora va bene così
// probabilmente è da spezzettare
typedef struct {
    // Tempi e durata
    int sim_duration;        
    int n_nano_secs;        
    
    // Attori
    int nof_workers;         
    int nof_users;           
    int n_new_users;         
    int max_users_per_group; 
    
    // Tempi medi di servizio (percentuali da calcolare nel codice)
    int avg_srvc_primi;      
    int avg_srvc_main_course;
    int avg_srvc_coffee;     
    int avg_srvc_cassa;      
    
    // Postazioni per stazione 
    int nof_wk_seats_primi;
    int nof_wk_seats_secondi;
    int nof_wk_seats_coffee;
    int nof_wk_seats_cassa;
    
    // Logistica tavoli e cibo
    int nof_table_seats;     
    int max_porzioni_primi;  
    int max_porzioni_secondi;
    int avg_refill_primi;    
    int avg_refill_secondi;  
    int avg_refill_time;     
    
    // Costi 
    float price_primi;
    float price_secondi;
    float price_coffee;
    
    // Comportamento e Terminazione
    int nof_pause;           
    int overload_threshold;  
    int stop_duration;       
} Configurazione;

#endif