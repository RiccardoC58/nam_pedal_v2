/*
 Copyright (C) 2024  Greg Smith

Licensed under the Apache License, Version 2.0 (the "License");
you may not use this file except in compliance with the License.
You may obtain a copy of the License at

        http://www.apache.org/licenses/LICENSE-2.0

Unless required by applicable law or agreed to in writing, software
distributed under the License is distributed on an "AS IS" BASIS,
WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
See the License for the specific language governing permissions and
limitations under the License.
 
*/


#include <inttypes.h>
#include <string.h>
#include <stdlib.h>
#include "sdkconfig.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "freertos/event_groups.h"
#include "esp_check.h"
#include "esp_log.h"
#include "usb/usb_host.h"
#include "nvs_flash.h"
//#include "esp_vfs.h"
//#include "esp_vfs_fat.h"
#include "esp_ota_ops.h"
#include "sys/param.h"
//#include "esp_event.h"
#include "ctype.h"
#include "USB_GUI.h"


#include "nam_audio/effects.h"
#include "storage/factory_presets.h"
#include "drivers/usb_audio.h"



#define MAX_TX_BUFFER         (4096 ) 
#define MAX_RX_BUFFER         (26*MAX_TX_BUFFER) 
#define MAX_TEXT_LENGTH         32
#define MAX_PRESETS              20

static const char *TAG = "USB_GUI";

static void build_params_json(void);

#include "driver/uart.h"
#include "nam_audio/effects.h"


extern bool GUI_PORT_MAIN;
uart_port_t GUI_UART_NUM = (uart_port_t)2;


// Definisci la porta UART e i PIN (cambiali in base al tuo schema)
//#define GUI_UART_NUM       UART_NUM_0 // UART_NUM_2
#define GUI_UART_BUF_SIZE    2048


bool midi_manage_PC(uint8_t);
bool midi_manage_CC(uint8_t, uint8_t);
extern void setMidiChannel(int );

extern void usb_audio_set_pedal_bypass(const bool bypass);
extern "C" void coyopedal_pedal_dsp_set_pedal_bypass(const bool bypass);
extern "C" bool coyopedal_ui_control_set_param(const uint8_t block, const uint8_t index, const int16_t value);
extern "C" bool coyopedal_ui_control_set_enabled(const uint8_t, bool);
extern "C" bool coyopedal_ui_control_load_preset(const unsigned index); 
extern "C" unsigned coyopedal_active_model(void);
extern esp_err_t coyopedal_model_import(const char *, const char *, uint8_t*, size_t) ;
extern "C" bool coyopedal_pedal_dsp_pedal_bypassed(void);

int startRowDataTransfer(size_t nData);

static char *localRxBuffer;
static char *localTxBuffer;


tWebConfigData WebConfig;
tWebConfigData* pWebConfig = &WebConfig;




/*static const char* const gui_block_names[COYOPEDAL_FX_BLOCK_COUNT] = {
    "gate", "compressor", "overdrive", "reverb", "modulation", "delay",
};*/

/*
static const amp_param_t amp_params[AMP_COUNT] = {
    {"INPUT", -120, 120, 20, 0}, {"DRIVE", 0, 180, 85, 0}, {"LEVEL", -180, 60, -30, 0},
    {"BASS", -120, 120, 0, 0},   {"MID", -120, 120, 0, 0}, {"TREBLE", -120, 120, 0, 0},
};

extern coyopedal_fx_param_info_t kGateHard[] ;
 {
    {"THRESH", COYOPEDAL_FX_UNIT_DECIBEL_TENTHS, -800, -200, 10, -600, -600},
    {"RELEASE", COYOPEDAL_FX_UNIT_MILLISECONDS, 20, 500, 10, 120, 120},
};

extern coyopedal_fx_param_info_t kCompStudio[];  = {
    {"THRESH", COYOPEDAL_FX_UNIT_DECIBEL_TENTHS, -400, 0, 10, -180, -180},
    {"RATIO", COYOPEDAL_FX_UNIT_RATIO_TENTHS, 15, 200, 5, 40, 40},
    {"ATTACK", COYOPEDAL_FX_UNIT_MILLISECONDS, 1, 100, 1, 10, 10},
    {"RELEASE", COYOPEDAL_FX_UNIT_MILLISECONDS, 20, 1000, 10, 150, 150},
    {"MAKEUP", COYOPEDAL_FX_UNIT_DECIBEL_TENTHS, 0, 240, 5, 0, 0},
};

extern coyopedal_fx_param_info_t kDriveKlon[];  = {
    {"DRIVE", COYOPEDAL_FX_UNIT_DECIBEL_TENTHS, 0, 400, 5, 200, 200},
    {"TONE", COYOPEDAL_FX_UNIT_HERTZ, 1500, 8000, 100, 4000, 4000},
    {"LEVEL", COYOPEDAL_FX_UNIT_DECIBEL_TENTHS, -200, 60, 5, 0, 0},
};

extern coyopedal_fx_param_info_t kVerbSpring[]; = {
    {"OUTPUT", COYOPEDAL_FX_UNIT_OUTPUT_MODE, 0, 1, 1, 0, 0},
    {"MIX", COYOPEDAL_FX_UNIT_PERCENT, 0, 100, 1, 25, 25},
    {"DECAY", COYOPEDAL_FX_UNIT_MILLISECONDS, 200, 8000, 100, 1800, 1800},
    {"DAMPING", COYOPEDAL_FX_UNIT_PERCENT, 0, 100, 1, 50, 50},
    {"PREDELAY", COYOPEDAL_FX_UNIT_MILLISECONDS, 0, 120, 5, 20, 20},
};

// The rate is in tenths of a hertz: a chorus at its slowest is well under 1 Hz, which
// whole hertz cannot express.
extern coyopedal_fx_param_info_t kModChorus[];  = {
    {"RATE", COYOPEDAL_FX_UNIT_HERTZ_TENTHS, 1, 100, 1, 8, 8},
    {"DEPTH", COYOPEDAL_FX_UNIT_PERCENT, 0, 100, 1, 40, 40},
    {"DELAY", COYOPEDAL_FX_UNIT_MILLISECONDS, 5, 35, 1, 16, 16},
    {"MIX", COYOPEDAL_FX_UNIT_PERCENT, 0, 100, 1, 45, 45},
};

// The delay's controls. TIME goes to two seconds, which the attached buffer has to be
// able to hold; the block clamps to what it actually has rather than pretending.
extern coyopedal_fx_param_info_t  kDelayDigital[]; = {
    {"TIME", COYOPEDAL_FX_UNIT_MILLISECONDS, 20, 2000, 10, 400, 400},
    {"FEEDBK", COYOPEDAL_FX_UNIT_PERCENT, 0, 95, 1, 35, 35},
    {"MIX", COYOPEDAL_FX_UNIT_PERCENT, 0, 100, 1, 30, 30},
};*/

extern "C" coyopedal_preset_record_t* getActivePresetData() ;
 


static void add_param_values(int param,int v_min, int v_max, int value, const char *Name)
{

    char str_val[64];
     sprintf(str_val, "%d", param);
    json_gen_push_object(&pWebConfig->jstr, str_val);

        // add param details
    json_gen_obj_set_float(&pWebConfig->jstr, "Val", value);
    json_gen_obj_set_float(&pWebConfig->jstr, "Min", v_min);
    json_gen_obj_set_float(&pWebConfig->jstr, "Max", v_max);
    json_gen_obj_set_string(&pWebConfig->jstr, "NAME", Name);

    json_gen_pop_object(&pWebConfig->jstr);
}
/****************************************************************************
* NAME:        
* DESCRIPTION: 
* PARAMETERS:  
* RETURN:      none
* NOTES:       none
****************************************************************************/
static void build_params_json(void)
{
  
    //tTonexParameter* param_ptr;
    const coyopedal_preset_record_t* const preset = getActivePresetData();
    // init generation of json response
    json_gen_str_start(&pWebConfig->jstr, localTxBuffer, MAX_TX_BUFFER, NULL, NULL);

    // start json object, adds {
    json_gen_start_object(&pWebConfig->jstr);

    // add response
    json_gen_obj_set_string(&pWebConfig->jstr, "CMD", "GETPARAMS");

    json_gen_push_object(&pWebConfig->jstr, "PARAMS");
// hard gate
    add_param_values(PARAM_NOISE_GATE_ENABLE,0,1,preset->blocks[0].enabled? 1:0 , "Enable");
    add_param_values(PARAM_NOISE_GATE_THRESHOLD,-80,-20,preset->blocks[0].params[0]/10, "Threshold");
    add_param_values(PARAM_NOISE_GATE_RELEASE,20,500,preset->blocks[0].params[1], "Release");

// compressor 

    add_param_values(PARAM_COMP_ENABLE,0,1,preset->blocks[1].enabled? 1:0 , "Enable");
    add_param_values(PARAM_COMP_THRESHOLD,-40,-0,preset->blocks[1].params[0]/10,  "Threshold");
    add_param_values(PARAM_COMP_RATIO,1,20,preset->blocks[1].params[1]/10, "Ratio"); // da modificare per step 
    add_param_values(PARAM_COMP_ATTACK,1,100,preset->blocks[1].params[2], "Attack");
    add_param_values(PARAM_COMP_RELEASE,20,1000,preset->blocks[1].params[3], "Release");
    add_param_values(PARAM_COMP_MAKE_UP,0,24,preset->blocks[1].params[4]/10, "Make Up");

    // overdrive
    add_param_values(PARAM_OVERDRIVE_ENABLE,0,1,preset->blocks[2].enabled? 1:0 , "Enable");
    add_param_values(PARAM_OVERDRIVE_DRIVE,0,40,preset->blocks[2].params[0]/10 , "Drive");
    add_param_values(PARAM_OVERDRIVE_TONE,1500,8000,preset->blocks[2].params[1] , "Tone");
    add_param_values(PARAM_OVERDRIVE_LEVEL,-20,6,preset->blocks[2].params[2]/10 , "Level");

    // reverb
    add_param_values(PARAM_REVERB_ENABLE,0,1,preset->blocks[3].enabled? 1:0 , "Enable");
    add_param_values(PARAM_REVERB_OUTMODE,0,1,preset->blocks[3].params[0], "OutMode"); // switch
    add_param_values(PARAM_REVERB_MIX,0,100,preset->blocks[3].params[1], "Mix");
    add_param_values(PARAM_REVERB_DECAY,200,8000,preset->blocks[3].params[2], "Decay");
    add_param_values(PARAM_REVERB_DAMPING,0,100,preset->blocks[3].params[3], "Damping");
    add_param_values(PARAM_REVERB_PREDELAY,0,120,preset->blocks[3].params[4], "Pre Delay");
   
    // chorus The rate is in tenths of a hertz: a chorus at its slowest is well under 1 Hz, which
// whole hertz cannot express.
    add_param_values(PARAM_CHORUS_ENABLE,0,1,preset->blocks[4].enabled? 1:0 , "Enable");
    add_param_values(PARAM_CHORUS_RATE,1,100,preset->blocks[4].params[0] , "Rate");
    add_param_values(PARAM_CHORUS_DEPTH,0,100,preset->blocks[4].params[1] , "Depth");
    add_param_values(PARAM_CHORUS_DELAY,5,35,preset->blocks[4].params[2] , "Delay");
    add_param_values(PARAM_CHORUS_MIX,0,100,preset->blocks[4].params[3] , "Mix");
// digital delay
    add_param_values(PARAM_DELAY_ENABLE,0,1,preset->blocks[5].enabled? 1:0 , "Enable");
    add_param_values(PARAM_DELAY_TIME,20,2000,preset->blocks[5].params[0] , "Time");
    add_param_values(PARAM_DELAY_FEEDBACK,0,95,preset->blocks[5].params[1] , "Feedback");
    add_param_values(PARAM_DELAY_MIX,0,100,preset->blocks[5].params[1] , "Mix");

// amp

    add_param_values(GLOBAL_AMP_BYPASS,0,1, usb_audio_pedal_bypassed() ? 1:0 , "Bypass");
    add_param_values(PARAM_MODEL_INPUT,-12,12,preset->amp[0]/10 , "Input");
    add_param_values(PARAM_MODEL_GAIN,0,18,preset->amp[1]/10 , "Drive");
    add_param_values(PARAM_MODEL_VOLUME,-18,6,preset->amp[2]/10 , "Level");
    add_param_values(PARAM_AMP_BASS,-12,12,preset->amp[3] , "Bass");
    add_param_values(PARAM_AMP_MID,-12,12,preset->amp[4] , "Mid");
    add_param_values(PARAM_AMP_TREBLE,-12,12,preset->amp[5] , "Treble");

    add_param_values(GLOBAL_DSP_BYPASS,0,1, coyopedal_pedal_dsp_pedal_bypassed() ? 1:0 , "Bypass");

    // add the } for PARAMS
    json_gen_pop_object(&pWebConfig->jstr);

    // add the } for end
    json_gen_end_object(&pWebConfig->jstr);

    // end generation
    json_gen_str_end(&pWebConfig->jstr);


}

/****************************************************************************
* NAME:        
* DESCRIPTION: 
* PARAMETERS:  
* RETURN:      none
* NOTES:       none
****************************************************************************/
[[maybe_unused]] static  void  USB_GUI_SEND_RESPONSE(void)
{


    // init generation of json response
    json_gen_str_start(&pWebConfig->jstr, localTxBuffer, MAX_TX_BUFFER, NULL, NULL);

    // start json object, adds {
    json_gen_start_object(&pWebConfig->jstr);

    // add response
    json_gen_obj_set_string(&pWebConfig->jstr, "CMD", "GETCONFIG");

    // radioa add config
//    json_gen_obj_set_int(&pWebConfig->jstr, "BT_MODE", control_get_config_item_int(CONFIG_ITEM_BT_MODE));
//    json_gen_obj_set_int(&pWebConfig->jstr, "BT_CHOC_EN", control_get_config_item_int(CONFIG_ITEM_MV_CHOC_ENABLE));
//    json_gen_obj_set_int(&pWebConfig->jstr, "BT_MD1_EN", control_get_config_item_int(CONFIG_ITEM_XV_MD1_ENABLE));
//    json_gen_obj_set_int(&pWebConfig->jstr, "BT_AMPCTRL_EN", control_get_config_item_int(CONFIG_ITEM_AMPERO_CONTROL_ENABLE));
//    json_gen_obj_set_int(&pWebConfig->jstr, "BT_CUST_EN", control_get_config_item_int(CONFIG_ITEM_CUSTOM_BT_ENABLE));
    //    json_gen_obj_set_int(&pWebConfig->jstr, "BT_MIDI_CC", control_get_config_item_int(CONFIG_ITEM_ENABLE_BT_MIDI_CC));
//    json_gen_obj_set_int(&pWebConfig->jstr, "WIFI_MODE", control_get_config_item_int(CONFIG_ITEM_WIFI_MODE));
//    json_gen_obj_set_int(&pWebConfig->jstr, "WIFI_POWER", control_get_config_item_int(CONFIG_ITEM_WIFI_TX_POWER));

  //  control_get_config_item_string(CONFIG_ITEM_WIFI_SSID, str_val);
  //  json_gen_obj_set_string(&pWebConfig->jstr, "WIFI_SSID", str_val);

  //  control_get_config_item_string(CONFIG_ITEM_WIFI_PASSWORD, str_val);
  //  json_gen_obj_set_string(&pWebConfig->jstr, "WIFI_PW", str_val);


//    control_get_config_item_string(CONFIG_ITEM_BT_CUSTOM_NAME, str_val);
//    json_gen_obj_set_string(&pWebConfig->jstr, "BT_CUST_NAME", str_val);

// UTILE***
//    json_gen_obj_set_int(&pWebConfig->jstr, "S_MIDI_EN", control_get_config_item_int(CONFIG_ITEM_MIDI_ENABLE));
//    json_gen_obj_set_int(&pWebConfig->jstr, "S_MIDI_CH", control_get_config_item_int(CONFIG_ITEM_MIDI_CHANNEL));


//    json_gen_push_array(&pWebConfig->jstr, "PRESET_COLORS");
//    for (uint8_t preset_index = 0; preset_index < MAX_PRESETS; preset_index++)
//    {
//        uint32_t preset_color;
//        if (params_colors_get_color(preset_index, &preset_color) == ESP_OK)
//        {
//            char color[8];
//            snprintf(color, 8, "#%06X", (unsigned int)preset_color);
//            json_gen_arr_set_string(&pWebConfig->jstr, color);
//        }
//    }
//    json_gen_pop_array(&pWebConfig->jstr);
  
//UTILE***

    json_gen_push_array(&pWebConfig->jstr, "PRESET_ORDER");
    for (uint8_t index = 0; index < MAX_PRESETS; index++)
    {


        //        json_gen_arr_set_int(&pWebConfig->jstr, control_get_preset_order()[index]);
    }
    json_gen_pop_array(&pWebConfig->jstr);

    // add the }
    json_gen_end_object(&pWebConfig->jstr);

    // end generation
    json_gen_str_end(&pWebConfig->jstr);

    ESP_LOGI(TAG, "Json: %s", localTxBuffer);

}

/****************************************************************************
* NAME:        
* DESCRIPTION: 
* PARAMETERS:  
* RETURN:      none
* NOTES:       none
****************************************************************************/
static void build_active_preset_json(void)
{
    // init generation of json response
    json_gen_str_start(&pWebConfig->jstr, localTxBuffer, MAX_TX_BUFFER, NULL, NULL);

    // start json object, adds {
    json_gen_start_object(&pWebConfig->jstr);

    // add response
    json_gen_obj_set_string(&pWebConfig->jstr, "CMD", "GETPRESET");

    // add preset details
    json_gen_obj_set_int(&pWebConfig->jstr, "INDEX", (int)coyopedal_preset_active());

    // add the }
    json_gen_end_object(&pWebConfig->jstr);

    // end generation
    json_gen_str_end(&pWebConfig->jstr);

}
/****************************************************************************
* NAME:        
* DESCRIPTION: 
* PARAMETERS:  
* RETURN:      none
* NOTES:       none
****************************************************************************/
static void build_active_profile_json(void)
{
    // init generation of json response
    json_gen_str_start(&pWebConfig->jstr, localTxBuffer, MAX_TX_BUFFER, NULL, NULL);

    // start json object, adds {
    json_gen_start_object(&pWebConfig->jstr);

    // add response
    json_gen_obj_set_string(&pWebConfig->jstr, "CMD", "GETPROFILE");

    // add preset details
    json_gen_obj_set_int(&pWebConfig->jstr, "INDEX", (int)coyopedal_active_model());

    // add the }
    json_gen_end_object(&pWebConfig->jstr);

    // end generation
    json_gen_str_end(&pWebConfig->jstr);

}

/****************************************************************************
* NAME:        
* DESCRIPTION: 
* PARAMETERS:  
* RETURN:      none
* NOTES:       none
****************************************************************************/
static void build_preset_names_json()
{
    // init generation of json response
   json_gen_str_start(&pWebConfig->jstr, localTxBuffer, MAX_TX_BUFFER, NULL, NULL);

    // start json object, adds {
    json_gen_start_object(&pWebConfig->jstr);

    // add response
    json_gen_obj_set_string(&pWebConfig->jstr, "CMD", "GETPRESETNAMES");

    // add preset details
    json_gen_push_object(&pWebConfig->jstr, "PRESET_NAMES");
    uint8_t count = coyopedal_preset_count();
    coyopedal_preset_record_t out;
    for (uint8_t i = 0; i < count; i++)
    {
        coyopedal_preset_read(i, &out);
        char preset_index_string[5];
        sprintf(preset_index_string, "%d", i);
        //printf("debug ric (wifibuild names)%s; %s\n", preset_index_string, pWebConfig->PresetNames[preset_index]);
        json_gen_obj_set_string(&pWebConfig->jstr, preset_index_string, out.name);
    }
    json_gen_pop_object(&pWebConfig->jstr);

    // add the }
    json_gen_end_object(&pWebConfig->jstr);

    // end generation
    json_gen_str_end(&pWebConfig->jstr);

}
/****************************************************************************
* NAME:        
* DESCRIPTION: 
* PARAMETERS:  
* RETURN:      none
* NOTES:       none
****************************************************************************/
static void build_profile_names_json()
{
    // init generation of json response
   json_gen_str_start(&pWebConfig->jstr, localTxBuffer, MAX_TX_BUFFER, NULL, NULL);

    // start json object, adds {
    json_gen_start_object(&pWebConfig->jstr);

    // add response
    json_gen_obj_set_string(&pWebConfig->jstr, "CMD", "GETPROFILENAMES");

    // add preset details
    json_gen_push_object(&pWebConfig->jstr, "PROFILES");

    for (uint8_t i = 0; i < coyopedal_model_count; i++)
    {
        char profile_index_string[5];
        sprintf(profile_index_string, "%d", i);
        //printf("debug ric (wifibuild names)%s; %s\n", preset_index_string, pWebConfig->PresetNames[preset_index]);
        json_gen_obj_set_string(&pWebConfig->jstr, profile_index_string, coyopedal_models[i].name);
    }
    json_gen_pop_object(&pWebConfig->jstr);

    // add the }
    json_gen_end_object(&pWebConfig->jstr);

    // end generation
    json_gen_str_end(&pWebConfig->jstr);

}

/****************************************************************************
* NAME:        
* DESCRIPTION: 
* PARAMETERS:  
* RETURN:      none
* NOTES:       none
****************************************************************************/
static bool gui_decode_and_update_parameter(int index, int16_t iVal) 
{
    bool ret=false;
    if(index == PARAM_DELAY_ENABLE )
        ret= coyopedal_ui_control_set_enabled(DELAY_BLOCK, (bool) iVal);
    else if(index == PARAM_DELAY_TIME)
        ret= coyopedal_ui_control_set_param(DELAY_BLOCK, 0, iVal);
    else if(index == PARAM_DELAY_FEEDBACK )
        ret= coyopedal_ui_control_set_param(DELAY_BLOCK, 1, iVal); 
    else if(index == PARAM_DELAY_MIX)
        ret= coyopedal_ui_control_set_param(DELAY_BLOCK, 2, iVal); 
    

    else if(index == PARAM_TUNER){
    }

    else if(index == PARAM_NOISE_GATE_ENABLE)
        ret= coyopedal_ui_control_set_enabled(DELAY_BLOCK, (bool) iVal);
    else if(index == PARAM_NOISE_GATE_THRESHOLD)
        ret= coyopedal_ui_control_set_param(GATE_BLOCK, 0, iVal); 
    else if(index == PARAM_NOISE_GATE_RELEASE)
        ret= coyopedal_ui_control_set_param(GATE_BLOCK, 1, iVal); 

// compressor
    else if(index == PARAM_COMP_ENABLE)
        ret= coyopedal_ui_control_set_enabled(COMPRESSOR_BLOCK, (bool) iVal);
  else if(index == PARAM_COMP_RATIO)
    ret= coyopedal_ui_control_set_param(COMPRESSOR_BLOCK, 1, iVal*10); 
  else if(index ==  PARAM_COMP_THRESHOLD)
    ret= coyopedal_ui_control_set_param(COMPRESSOR_BLOCK, 0, iVal*10); 
  else if(index == PARAM_COMP_MAKE_UP)
    ret= coyopedal_ui_control_set_param(COMPRESSOR_BLOCK, 4, iVal); 
  else if(index == PARAM_COMP_ATTACK)
    ret= coyopedal_ui_control_set_param(COMPRESSOR_BLOCK, 2, iVal); 
  else if(index == PARAM_COMP_RELEASE)
    ret= coyopedal_ui_control_set_param(COMPRESSOR_BLOCK, 3, iVal); 

// amplifier

  else if(index == PARAM_AMP_BASS)
    ret= coyopedal_ui_control_set_param(AMPLIFIER_BLOCK, 3, iVal*10); 

  else if(index == PARAM_AMP_MID)
    ret= coyopedal_ui_control_set_param(AMPLIFIER_BLOCK, 4, iVal*10); 
  else if(index == PARAM_AMP_TREBLE)
    ret= coyopedal_ui_control_set_param(AMPLIFIER_BLOCK, 5, iVal*10); 
// chorus

  else if(index == PARAM_CHORUS_ENABLE)
        ret= coyopedal_ui_control_set_enabled(MODULATION_BLOCK, (bool) iVal);
  else if(index == PARAM_CHORUS_RATE)
    ret= coyopedal_ui_control_set_param(MODULATION_BLOCK, 0, iVal*10); 
  else if(index == PARAM_CHORUS_DEPTH)
    ret= coyopedal_ui_control_set_param(MODULATION_BLOCK, 1, iVal); 
  else if(index == PARAM_CHORUS_DELAY)
    ret= coyopedal_ui_control_set_param(MODULATION_BLOCK, 2, iVal); 
  else if(index == PARAM_CHORUS_MIX)
    ret= coyopedal_ui_control_set_param(MODULATION_BLOCK, 3, iVal); 


  else if(index == PARAM_OVERDRIVE_ENABLE)
        ret= coyopedal_ui_control_set_enabled(OVERDRIVE_BLOCK, (bool) iVal);
  else if(index == PARAM_OVERDRIVE_DRIVE)
    ret= coyopedal_ui_control_set_param(OVERDRIVE_BLOCK, 0, iVal*10); 
  else if(index == PARAM_OVERDRIVE_TONE)
    ret= coyopedal_ui_control_set_param(OVERDRIVE_BLOCK, 1, iVal); 
  else if(index == PARAM_OVERDRIVE_LEVEL)
    ret= coyopedal_ui_control_set_param(OVERDRIVE_BLOCK, 2, iVal*10); 
 
    // reverb

    else if(index == PARAM_REVERB_ENABLE)
        ret= coyopedal_ui_control_set_enabled(REVERB_BLOCK, (bool) iVal);
    else if(index == PARAM_REVERB_DECAY)
        ret= coyopedal_ui_control_set_param(REVERB_BLOCK, 2, iVal); 
    else if(index == PARAM_REVERB_PREDELAY)
        ret= coyopedal_ui_control_set_param(REVERB_BLOCK, 4, iVal);     
    else if(index == PARAM_REVERB_DAMPING)
        ret= coyopedal_ui_control_set_param(REVERB_BLOCK, 3, iVal);     
    else if(index == PARAM_REVERB_MIX)
        ret= coyopedal_ui_control_set_param(REVERB_BLOCK, 1, iVal); 
    else if(index == PARAM_REVERB_OUTMODE)
        ret= coyopedal_ui_control_set_param(REVERB_BLOCK, 0, iVal); 
    
// amp model

    else if(index == PARAM_MODEL_GAIN)
        ret= coyopedal_ui_control_set_param(AMPLIFIER_BLOCK, 1, iVal*10); 
  else if(index == PARAM_MODEL_VOLUME)
        ret= coyopedal_ui_control_set_param(AMPLIFIER_BLOCK, 2, iVal*10); 
  else if(index == PARAM_MODEL_INPUT)
        ret= coyopedal_ui_control_set_param(AMPLIFIER_BLOCK, 3, iVal*10); 

    else if(index == PARAM_VIR_RESO){
    }
  else if(index == PARAM_VIR_MIC_1){
    }
  else if(index == PARAM_VIR_MIC_1_X){
    }
  else if(index == PARAM_VIR_MIC_1_Z){
    }
  else if(index == PARAM_VIR_MIC_2){
    }
  else if(index == PARAM_VIR_MIC_2_X){
    }
  else if(index == PARAM_VIR_MIC_2_Z){
    }
  else if(index == PARAM_VIR_BLEND){
    }
    else if(index == PARAM_CABSIM_BYPASS){
    }
    else if(index == GLOBAL_AMP_BYPASS){
        usb_audio_set_pedal_bypass(iVal);
        ret=true;
    }
    else if(index == GLOBAL_DSP_BYPASS){
        ret = true;
        coyopedal_pedal_dsp_set_pedal_bypass(iVal >0?true: false);
    }
    return ret;
}

/****************************************************************************
* NAME:        
* DESCRIPTION: 
* PARAMETERS:  
* RETURN:      none
* NOTES:       none
****************************************************************************/
static esp_err_t USB_GUI_DecodeCommand(char *req)
{
    uint8_t* buf = NULL;
    char str_val[64];
    int int_val;
    int ret =ESP_OK;
    
    char *line = strtok(localRxBuffer, "\r\n");

    while (line != NULL) {
        if (json_parse_start(&pWebConfig->jctx, line, strlen(line)) == OS_SUCCESS)
        {
                // get the command
                if (json_obj_get_string(&pWebConfig->jctx, "CMD", str_val, sizeof(str_val)) == OS_SUCCESS)
                {
                    ESP_LOGI(TAG, "WS got command %s", str_val);

                    if (strcmp(str_val, "GETPARAMS") == 0)
                    {
                        // send current params
                        ESP_LOGI(TAG, "Param request");
                        build_params_json() ;
                        // build json

                        // build packet and send

                        strcat(localTxBuffer, "\n");
                       // ESP_LOGW("GETPAR", "%s", localTxBuffer);
                        uart_write_bytes(GUI_UART_NUM, localTxBuffer, strlen(localTxBuffer)); 

                    }
                    else if (strcmp(str_val, "GETCONFIG") == 0)
                    {
                        // send current config
                        ESP_LOGI(TAG, "Config request");

                        // build response
//                        wifi_build_config_json();
                        
                        // build packet and send
                    }
                    else if (strcmp(str_val, "GETPRESET") == 0)
                    {

                        // send current preset details
                        ESP_LOGI(TAG, "Preset request");
                        
                        // build json response
                        build_active_preset_json();
                        
                        // build packet and send

                        strcat(localTxBuffer, "\n");
                        //ESP_LOGI(TAG, "%s",localTxBuffer);
                        uart_write_bytes(GUI_UART_NUM, localTxBuffer, strlen(localTxBuffer)); 
                   }
                    else if (strcmp(str_val, "GETPROFILE") == 0)
                    {

                        // send current preset details
                        ESP_LOGI(TAG, "Profile request");
                        
                        // build json response
                        build_active_profile_json();
                        
                        // build packet and send

                        strcat(localTxBuffer, "\n");
                        //ESP_LOGI(TAG, "%s",localTxBuffer);
                        uart_write_bytes(GUI_UART_NUM, localTxBuffer, strlen(localTxBuffer)); 
                   }
                    else if (strcmp(str_val, "GETPRESETNAMES") == 0)
                    {
                        // send current preset details
                        ESP_LOGI(TAG, "Preset names request");

                        // build json response
                        build_preset_names_json();
                        // build packet and send
                          strcat(localTxBuffer, "\n");
//                        ESP_LOGI(TAG, "%s",localTxBuffer);
                        uart_write_bytes(GUI_UART_NUM, localTxBuffer, strlen(localTxBuffer)); 
                    }
                    else if (strcmp(str_val, "GETPROFILENAMES") == 0)
                    {
                        // send current preset details
//                        ESP_LOGI(TAG, "Preset names request");

                        // build json response
                        build_profile_names_json();
                        // build packet and send
                          strcat(localTxBuffer, "\n");
                        ESP_LOGI(TAG, "%s",localTxBuffer);
                        uart_write_bytes(GUI_UART_NUM, localTxBuffer, strlen(localTxBuffer)); 
                    }

                    else if (strcmp(str_val, "SETCONFIG") == 0)
                    {
                        // set config
                        ESP_LOGI(TAG, "Config Set");


                        if (json_obj_get_int(&pWebConfig->jctx, "S_MIDI_CH", &int_val) == OS_SUCCESS)
                        {
                            setMidiChannel(int_val);        
                        }


/*                        
                        if (json_obj_get_int(&pWebConfig->jctx, "BT_MODE", &int_val) == OS_SUCCESS)
                        {
                            control_set_config_item_int(CONFIG_ITEM_BT_MODE, int_val);
                        }

                        if (json_obj_get_int(&pWebConfig->jctx, "BT_CHOC_EN", &int_val) == OS_SUCCESS)
                        {
                            control_set_config_item_int(CONFIG_ITEM_MV_CHOC_ENABLE, int_val);
                        }

                        if (json_obj_get_int(&pWebConfig->jctx, "BT_MD1_EN", &int_val) == OS_SUCCESS)
                        {
                            control_set_config_item_int(CONFIG_ITEM_XV_MD1_ENABLE, int_val);
                        }

                        if (json_obj_get_int(&pWebConfig->jctx, "BT_AMPCTRL_EN", &int_val) == OS_SUCCESS)
                        {
                            control_set_config_item_int(CONFIG_ITEM_AMPERO_CONTROL_ENABLE, int_val);
                        }
                        // pause a little to allow control task a chance to process    
                        vTaskDelay(pdMS_TO_TICKS(250));    

                        if (json_obj_get_int(&pWebConfig->jctx, "BT_CUST_EN", &int_val) == OS_SUCCESS)
                        {
                            control_set_config_item_int(CONFIG_ITEM_CUSTOM_BT_ENABLE, int_val);
                        }
                        
                        if (json_obj_get_string(&pWebConfig->jctx, "BT_CUST_NAME", str_val, sizeof(str_val)) == OS_SUCCESS)
                        {
                            control_set_config_item_string(CONFIG_ITEM_BT_CUSTOM_NAME, str_val);
                        }

                        if (json_obj_get_int(&pWebConfig->jctx, "BT_MIDI_CC", &int_val) == OS_SUCCESS)
                        {
                            control_set_config_item_int(CONFIG_ITEM_ENABLE_BT_MIDI_CC, int_val);
                        }
                        
  
  
                        vTaskDelay(pdMS_TO_TICKS(250));

                        // save it and reboot after
                        control_save_user_data(1);*/
                    }
/*                    else if (strcmp(str_val, "SETWIFI") == 0)
                    {
                        // set config
                        ESP_LOGI(TAG, "WiFi Set");

                        if (json_obj_get_int(&pWebConfig->jctx, "WIFI_MODE", &int_val) == OS_SUCCESS)
                        {
                            control_set_config_item_int(CONFIG_ITEM_WIFI_MODE, int_val);
                        }

                        if (json_obj_get_string(&pWebConfig->jctx, "WIFI_SSID", str_val, sizeof(str_val)) == OS_SUCCESS)
                        {
                            control_set_config_item_string(CONFIG_ITEM_WIFI_SSID, str_val);
                        }

                        if (json_obj_get_string(&pWebConfig->jctx, "WIFI_PW", str_val, sizeof(str_val)) == OS_SUCCESS)
                        {
                            control_set_config_item_string(CONFIG_ITEM_WIFI_PASSWORD, str_val);
                        }

                        if (json_obj_get_int(&pWebConfig->jctx, "WIFI_POWER", &int_val) == OS_SUCCESS)
                        {
                            control_set_config_item_int(CONFIG_ITEM_WIFI_TX_POWER, int_val);
                        }

 
                        vTaskDelay(pdMS_TO_TICKS(250));

                        // save it and reboot after
//                        control_save_user_data(1); 
                    }  */              
                    else if (strcmp(str_val, "SETPARAM") == 0)
                    { 
                        int index;
                        float value;

                        ESP_LOGI(TAG, "Set Param");
                        
                        if (json_obj_get_int(&pWebConfig->jctx, "INDEX", &index) == OS_SUCCESS)
                        {
                            if (json_obj_get_float(&pWebConfig->jctx, "VALUE", &value) == OS_SUCCESS)
                            {
                                ret = gui_decode_and_update_parameter(index, (int16_t)value);
                                if(!ret)ESP_LOGW("GUI", "setting of patram %d not implemented or wrong %f value", index, value);
                            }
                            else
                            {
                                ESP_LOGW(TAG, "Could't find param value");
                            }
                        }
                    }
                    else if (strcmp(str_val, "SETPRESET") == 0)
                    {
                        // set preset

                        if (json_obj_get_int(&pWebConfig->jctx, "PRESET", &int_val) == OS_SUCCESS)
                        {
                            if( !coyopedal_ui_control_load_preset((unsigned) int_val))
                                    ESP_LOGW("GUI"," preset %d error", int_val);
                            else{
                                build_params_json();
                        // build packet and send
                                strcat(localTxBuffer, "\n");
                                uart_write_bytes(GUI_UART_NUM, localTxBuffer, strlen(localTxBuffer)); 
                                build_active_profile_json();
                                strcat(localTxBuffer, "\n");
                                uart_write_bytes(GUI_UART_NUM, localTxBuffer, strlen(localTxBuffer)); 
                            }

                        }
                    }
                    else if (strcmp(str_val, "SETPROFILE") == 0)
                    {
                        // set preset



                        if (json_obj_get_int(&pWebConfig->jctx, "PROFILE", &int_val) == OS_SUCCESS)
                        {
                              if(!coyopedal_load_model(int_val, str_val, sizeof(str_val)))ESP_LOGE("GUI", "%s", str_val);
                            //   control_request_preset_index(int_val);
                        }
                    }
                    else if (strcmp(str_val, "IMPORT_NAMB_META") == 0) //dummy
                    {
                        // set import NAMB
                        
/*
                            if (json_obj_get_string(&pWebConfig->jctx, "FILE_NAME", str_val, sizeof(str_val)) == OS_SUCCESS)
                        {
                            if (json_obj_get_int(&pWebConfig->jctx, "LENGHT", &int_val) == OS_SUCCESS)
                            {
                                if(startRowDataTransfer(int_val) == int_val){
                                    ESP_LOGI("IMPORT", "start %s, len %d", str_val, int_val);
                                    if(coyopedal_model_import(str_val, str_val, (uint8_t*)localRxBuffer, int_val) != int_val)
                                        ESP_LOGI("IMPORT", "ENDED successfully");
                                    else
                                        ESP_LOGE("IMPORT", "Data Transfer error");
                                }
                            }
                        }*/
                    }

                    else if (strcmp(str_val, "GETCHANGES") == 0)
                    { 
                        // check for any changes
                        if (pWebConfig->paramsChanged)
                        {
                            // send current params
                            ESP_LOGI(TAG, "Param update");

                            // build json

                        
                            // build packet and send
                            pWebConfig->paramsChanged = 0;
                        }
    
                        if (pWebConfig->presetChanged)
                        {
                            // send current preset
                            ESP_LOGI(TAG, "Preset update");

                            // build json response
//                            wifi_build_preset_json();
                        
                            // build packet and send

                            pWebConfig->presetChanged = 0;
                        }
    
             
                    }
                }

                json_parse_end(&pWebConfig->jctx);
        }
        line = strtok(NULL, "\r\n");
    }

    free(buf);
    return ret;
}

/****************************************************************************
* NAME:        
* DESCRIPTION: 
* PARAMETERS:  
* RETURN:      none
* NOTES:       none
****************************************************************************/

static inline  uint8_t hex_nibble(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return 0;
}

// Combina due char (es. 'F' e 'A') in un uint8_t (es. 0xFA = 250)
static inline uint8_t hex_pair_to_byte(char high, char low) {
    return (hex_nibble(high) << 4) | hex_nibble(low);
}

/****************************************************************************/
void manageNAMBjsonStream(void *arg){ 
    size_t nData=0;
    size_t nRead=0, l;
    char* dataPtr=nullptr;
    char fName[32];
    const char* tokens="{},:\n\r\" ";

    ESP_LOGI("IMPORT NAMB", "decoding started ...");
    strcpy(localTxBuffer, "{\"CMD\":\"MESSAGE\",\"DATA\":\"NAMB file trasfer to pedal ended... \"}\n");
    uart_write_bytes(GUI_UART_NUM, localTxBuffer, strlen(localTxBuffer)); 
    char *p = strtok(localRxBuffer, tokens);
    
    while(p != NULL){
//        if(strlen(p)<20)printf("%s\n",p);
        if(strstr(p, "FILE_NAME")){
             p = strtok(NULL, tokens);
            strcpy(fName, p);
            if((l=strlen(fName))>5)fName[l-5]=(char)0;
        }
        else if(strstr(p, "LENGHT")){
             p = strtok(NULL, tokens);
            nData = atoi(p);
            printf("len: %d;", nData);
        }
        else if(strstr(p, "DATA")){
             p = strtok(NULL, tokens);
             dataPtr = p;
             nRead = strlen(dataPtr);
             break;
        }
         p = strtok(NULL, tokens);
    }
    ESP_LOGI("IMPORT NAMB", "Import started ...\n");
    strcpy(localTxBuffer, "{\"CMD\":\"MESSAGE\",\"DATA\":\"NAMB file import started... \"}\n");
    uart_write_bytes(GUI_UART_NUM, localTxBuffer, strlen(localTxBuffer)); 

    if(nRead != nData*2){
        ESP_LOGE("Row data", "transfer error: nData %d; nRead: %d, check:%c%c%c%c%c", nData, nRead, dataPtr[nRead-4], dataPtr[nRead-3], dataPtr[nRead-2],dataPtr[nRead-1],dataPtr[nRead]);
        vTaskDelete(NULL); ;
    }
    for(int i=0, j=0; i<nData; i++, j+=2){
        localRxBuffer[i] = hex_pair_to_byte(dataPtr[j], dataPtr[j+1]);
    }
    if(coyopedal_model_import(fName, fName, (uint8_t*)localRxBuffer, nData) == ESP_OK){
        ESP_LOGI("IMPORT NAMB ", "ENDED successfully");
        strcpy(localTxBuffer, "{\"CMD\":\"MESSAGE\",\"DATA\":\"NAMB file import successfull... \"}\n");
        uart_write_bytes(GUI_UART_NUM, localTxBuffer, strlen(localTxBuffer)); 
        strcpy(localRxBuffer, "{\"CMD\":\"GETPROFILENAMES\"}\n");
        USB_GUI_DecodeCommand(localRxBuffer);
    }
    else{
        ESP_LOGE("IMPORT NAMB", "Data Transfer error");
        strcpy(localTxBuffer, "{\"CMD\":\"MESSAGE\",\"DATA\":\"NAMB file import ERROR... \"}\n");
        uart_write_bytes(GUI_UART_NUM, localTxBuffer, strlen(localTxBuffer)); 
    }
    vTaskDelete(NULL);; 
}
/****************************************************************************/
void USB_GUI_CheckData(void) {
    size_t avBytes = 0;
    size_t letti;
    // 1. Controlla velocemente se c'è qualcosa nel buffer hardware
    static size_t index=0;
    static bool busy = false;   
      
    if(busy)return;

    // gestire param e preset change proveniente da midi
    if(pWebConfig->paramsChanged ){
        strcpy (localRxBuffer, "{\"CMD\": \"GETPARAMS");
        USB_GUI_DecodeCommand(localRxBuffer);   
        pWebConfig->paramsChanged=0;
    }
    if(pWebConfig->presetChanged ){
        strcpy (localRxBuffer, "{\"CMD\": \"GETPARAMS");
        USB_GUI_DecodeCommand(localRxBuffer);   
        pWebConfig->presetChanged=0;
    }
    while(uart_get_buffered_data_len(GUI_UART_NUM, &avBytes) == ESP_OK && avBytes > 0) { // POSSIBLE cc or PC
        

        if((letti = uart_read_bytes(GUI_UART_NUM, &localRxBuffer[index], avBytes, 0))>0) {
            index += letti;
            localRxBuffer[index]=0;
            if(strchr(localRxBuffer, '\n')!= NULL){
                busy=true;                
                if(strstr(localRxBuffer, "IMPORT_NAMB")!= NULL){
                    esp_err_t  x = xTaskCreatePinnedToCore( manageNAMBjsonStream, "NAM_IMPORT_TASK", 6000, nullptr,
                                        20, nullptr, 0);
                    if(x != pdPASS)ESP_LOGE("NAM_IMPORT", "task start failed: err = %d", x);
                    
                }
                else
                //ESP_LOGW("GUI DATA IN", "%s\n",localRxBuffer); //debug
                    USB_GUI_DecodeCommand(localRxBuffer);

                index =0;
                busy=false;                
            }
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
/****************************************************************************
* NAME:        
* DESCRIPTION: 
* PARAMETERS:  
* RETURN:      
* NOTES:       
*****************************************************************************/
void USB_GUI_config(void)
{
    uint8_t GUI_TX_PIN = 8;
    uint8_t GUI_RX_PIN = 18;

    if(GUI_PORT_MAIN){
        GUI_UART_NUM=(uart_port_t)0;
        GUI_TX_PIN = 43;
        GUI_RX_PIN = 44;
    }
    else{
        GUI_UART_NUM=(uart_port_t)2;
        GUI_TX_PIN = 8;
        GUI_RX_PIN = 18;
    }   
    // 1. Configura i parametri di comunicazione
    uart_config_t uart_config = {
        .baud_rate = 19200,                     // <--- Velocità standard 
        .data_bits = UART_DATA_8_BITS,          // 8 bit di dati
        .parity    = UART_PARITY_DISABLE,       // Nessuna parità
        .stop_bits = UART_STOP_BITS_1,          // 1 bit di stop
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };
    
    // Applica la configurazione alla porta scelta
    ESP_ERROR_CHECK(uart_param_config(GUI_UART_NUM, &uart_config));

    // 2. Configura i PIN fisici dell'ESP32
    ESP_ERROR_CHECK(uart_set_pin(GUI_UART_NUM, GUI_TX_PIN, GUI_RX_PIN, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));

    // 3. Installa il driver allocando SOLO il buffer di ricezione
    // Parametri: (Porta, Rx_Buf_Size, Tx_Buf_Size, Queue_Size, Queue_Handle_Pointer, Interrupt_Alloc_Flags)
    ESP_ERROR_CHECK(uart_driver_install(
        GUI_UART_NUM, 
        GUI_UART_BUF_SIZE, // Alloca la RAM per il buffer di ricezione
        0,                // 0 per Tx Buffer (la trasmissione scriverà direttamente nei registri hardware)
        0,                // 0 per la dimensione della coda eventi (non usiamo eventi/thread dedicati)
        NULL,             // NULL per il puntatore della coda eventi
        0                 // 0 per i flag di interrupt predefiniti
    ));

    localRxBuffer = (char *)heap_caps_malloc(MAX_RX_BUFFER, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    localTxBuffer = (char *)heap_caps_malloc(MAX_TX_BUFFER, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    ESP_LOGI("GUI Task", "GUI task started\n");


}


