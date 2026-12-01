#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "esp_err.h"
#include "esp_system.h"
#include "esp_log.h"

#include "nam_audio/effects.h"
#include "nam_audio/processor.hpp"
#include "storage/model_catalog.h"
#include "storage/factory_presets.h"
#include "drivers/flash_storage.h"

//#include "runtime.h"
//#include "control.h"  //da native ui
#include "driver/uart.h"
#include "nam_audio/effects.h"
#include "../USB_GUI/USB_GUI.h"


// Definisci la porta UART e i PIN (cambiali in base al tuo schema)
#define MIDI_UART_NUM       UART_NUM_1// era la 2
#define MIDI_TX_PIN         18//17
#define MIDI_RX_PIN         19//16

static uint8_t midiChannel=0;

// Definisci la dimensione del buffer di ricezione RAM
// Deve essere abbastanza grande da contenere i pacchetti sporadici accumulati tra un polling e l'altro
#define MIDI_RX_BUF_SIZE  512 

extern uint8_t paramsChanged;
extern uint8_t presetChanged;

bool midi_manage_PC(uint8_t);
bool midi_manage_CC(uint8_t, uint8_t);


extern void usb_audio_set_pedal_bypass(const bool bypass);
extern "C" void coyopedal_pedal_dsp_set_pedal_bypass(const bool bypass);
extern "C" bool coyopedal_ui_control_load_preset(const unsigned index); 

//*************************************************** 
void setMidiChannel(int ch) 
{
    midiChannel =(uint8_t)ch;
}

//*************************************************** 
void init_Midi(void) {
    // 1. Configura i parametri di comunicazione
    uart_config_t uart_config = {
        .baud_rate = 31250,                     // <--- Velocità standard MIDI 1.0
        .data_bits = UART_DATA_8_BITS,          // 8 bit di dati
        .parity    = UART_PARITY_DISABLE,       // Nessuna parità
        .stop_bits = UART_STOP_BITS_1,          // 1 bit di stop
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };
    
    // Applica la configurazione alla porta scelta
    ESP_ERROR_CHECK(uart_param_config(MIDI_UART_NUM, &uart_config));

    // 2. Configura i PIN fisici dell'ESP32
    ESP_ERROR_CHECK(uart_set_pin(MIDI_UART_NUM, MIDI_TX_PIN, MIDI_RX_PIN, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));

    // 3. Installa il driver allocando SOLO il buffer di ricezione
    // Parametri: (Porta, Rx_Buf_Size, Tx_Buf_Size, Queue_Size, Queue_Handle_Pointer, Interrupt_Alloc_Flags)
    ESP_ERROR_CHECK(uart_driver_install(
        MIDI_UART_NUM, 
        MIDI_RX_BUF_SIZE, // Alloca la RAM per il buffer di ricezione
        0,                // 0 per Tx Buffer (la trasmissione scriverà direttamente nei registri hardware)
        0,                // 0 per la dimensione della coda eventi (non usiamo eventi/thread dedicati)
        NULL,             // NULL per il puntatore della coda eventi
        0                 // 0 per i flag di interrupt predefiniti
    ));
}


/************************************ */

void midiCheckData(void) {
    size_t avBytes = 0;
    uint8_t ccMask = 0xB0; // canale midi 1
    uint8_t pcMask = 0xC0;
    size_t letti;    
    // 1. Controlla velocemente se c'è qualcosa nel buffer hardware
    //printf("midi check data\n");
    while(uart_get_buffered_data_len(MIDI_UART_NUM, &avBytes) == ESP_OK && avBytes > 0) { // POSSIBLE cc or PC
        
        uint8_t status_byte;
        
        // 2. Sbircia il primo byte (lo Status) senza rimuoverlo, usando un timeout a 0
        // Leggiamo 1 solo byte per capire che tipo di messaggio sta arrivando
        while((letti = uart_read_bytes(MIDI_UART_NUM, &status_byte, 1, 0)>0) && (status_byte & (0xF0 | midiChannel)) != ccMask && status_byte != pcMask);
        
        if (letti == 1) {
            uint8_t tipo_messaggio = status_byte & 0xF0; // Isola il tipo (es. 0xB0 o 0xC0)
            uint8_t canale = (status_byte & 0x0F) + 1;    // Isola il canale MIDI (1-16)
            
            // --- GESTIONE CONTROL CHANGE (3 byte totali -> mancano 2 byte) ---
            if (tipo_messaggio == 0xB0) {
                uint8_t dati_cc[2];
                // Attendiamo un piccolissimo timeout (es. 2ms) per dare tempo al pacchetto di completarsi
                int byte_mancanti = uart_read_bytes(MIDI_UART_NUM, dati_cc, 2, pdMS_TO_TICKS(2));
                
                if (byte_mancanti == 2) {
                    uint8_t controller = dati_cc[0];
                    uint8_t valore     = dati_cc[1];
                    
                    // Fai qualcosa con il CC ricevuto
                    ESP_LOGI("[MIDI CC]", " Canale: %d | Controller: %d | Valore: %d\n", canale, controller, valore);
                    midi_manage_CC(controller, valore);

                }
            }
            
            // --- GESTIONE PROGRAM CHANGE (2 byte totali -> manca 1 byte) ---
            else if (tipo_messaggio == 0xC0) {
                uint8_t patch_pc;
                // Attendiamo il byte mancante con un piccolo timeout
                int byte_mancanti = uart_read_bytes(MIDI_UART_NUM, &patch_pc, 1, pdMS_TO_TICKS(2));
                
                if (byte_mancanti == 1) {
                    // Fai qualcosa con il PC ricevuto
                    ESP_LOGI("[MIDI PC]"," Canale: %d | Patch/Program: %d\n", canale, patch_pc);
                    midi_manage_PC(patch_pc);
                }
            }
            
            // --- ALTRI MESSAGGI (Note On, Clock, ecc.) ---
            else {
                // Se arriva un messaggio che non ti interessa (es. Note On, Pitch Bend), 
                // svuota il buffer di quel pacchetto per evitare di bloccare la UART.
                // Molti messaggi standard sono da 2 o 3 byte.
                uint8_t scarto[2];
                uart_read_bytes(MIDI_UART_NUM, scarto, 2, 0);
            }
        }
    }
}


bool midi_manage_CC(uint8_t controller, uint8_t value)
{
    bool enabled = value >64 ? true: false; 

// ********************* on off ********************

    if(controller == PARAM_NOISE_GATE_ENABLE)
            coyopedal_fx_set_enabled(COYOPEDAL_FX_GATE, enabled);
    else if(controller == PARAM_COMP_ENABLE)
            coyopedal_fx_set_enabled(COYOPEDAL_FX_COMPRESSOR, enabled);
    else if(controller == PARAM_DELAY_ENABLE)
            coyopedal_fx_set_enabled(COYOPEDAL_FX_DELAY, enabled);
    else if(controller == PARAM_CHORUS_ENABLE)
            coyopedal_fx_set_enabled(COYOPEDAL_FX_MODULATION, enabled);
    else if(controller == PARAM_OVERDRIVE_ENABLE)
            coyopedal_fx_set_enabled(COYOPEDAL_FX_OVERDRIVE, enabled);
    else if(controller == PARAM_REVERB_ENABLE)
            coyopedal_fx_set_enabled(COYOPEDAL_FX_REVERB, enabled);
    else if(controller == GLOBAL_DSP_BYPASS)
            coyopedal_pedal_dsp_set_pedal_bypass(enabled);// effects
    else if(controller == GLOBAL_AMP_BYPASS)
            usb_audio_set_pedal_bypass(enabled);// amp
    else if(controller == PARAM_CABSIM_BYPASS){}
    else 
        return false;
    paramsChanged =1;
    return true;
}

bool midi_manage_PC(uint8_t nam_preset)
{
    if( !coyopedal_ui_control_load_preset(nam_preset)){
        ESP_LOGW("GUI"," preset #%d setup error", nam_preset);
        return false;
    }
    else
        presetChanged =1;
    return true;
}