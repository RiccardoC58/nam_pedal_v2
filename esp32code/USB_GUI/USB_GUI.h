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

#pragma once
#include "json_parser.h"
#include "json_generator.h"
typedef struct 
{    
    jparse_ctx_t jctx;
    json_gen_str_t jstr;
    uint8_t paramsChanged=0;
    uint8_t presetChanged=0;
    uint8_t client_connected = 0;
} tWebConfigData;

// threadsafe API

#define GATE_BLOCK 0
#define COMPRESSOR_BLOCK 1
#define OVERDRIVE_BLOCK 2
#define REVERB_BLOCK 3
#define MODULATION_BLOCK 4
#define DELAY_BLOCK 5
#define AMPLIFIER_BLOCK 6

#define PARAM_DELAY_ENABLE 2      
#define PARAM_DELAY_TIME 5
#define PARAM_DELAY_FEEDBACK 6
#define PARAM_DELAY_MIX 8

#define PARAM_TUNER 9
#define  GLOBAL_BPM 10

#define PARAM_NOISE_GATE_ENABLE 14
#define PARAM_NOISE_GATE_THRESHOLD 15
#define PARAM_NOISE_GATE_RELEASE 16

#define PARAM_COMP_RATIO 17
#define PARAM_COMP_ENABLE 18
#define  PARAM_COMP_THRESHOLD 19
#define PARAM_COMP_MAKE_UP 20
#define PARAM_COMP_ATTACK 21 
#define PARAM_COMP_RELEASE 22 

#define PARAM_AMP_BASS 23
#define PARAM_AMP_MID 25
#define PARAM_AMP_TREBLE 28

#define PARAM_CHORUS_ENABLE 32
#define PARAM_CHORUS_RATE 35
#define PARAM_CHORUS_DEPTH 36
#define PARAM_CHORUS_DELAY 37
#define PARAM_CHORUS_MIX 33

#define PARAM_OVERDRIVE_ENABLE 40
#define PARAM_OVERDRIVE_DRIVE 41
#define PARAM_OVERDRIVE_TONE 42
#define PARAM_OVERDRIVE_LEVEL 43

#define PARAM_REVERB_DECAY 59 
#define PARAM_REVERB_PREDELAY 60
#define PARAM_REVERB_DAMPING 61
#define PARAM_REVERB_MIX 62
#define PARAM_REVERB_ENABLE 63
#define PARAM_REVERB_OUTMODE 64

#define PARAM_MODEL_GAIN 102
#define PARAM_MODEL_VOLUME 103
#define PARAM_MODEX_MIX 104
#define PARAM_MODEL_INPUT 105
#define PARAM_MODEL_DEPTH 107
#define PARAM_VIR_RESO 108
#define PARAM_VIR_MIC_1 109 
#define PARAM_VIR_MIC_1_X 110
#define PARAM_VIR_MIC_1_Z 111
#define PARAM_VIR_MIC_2 112
#define PARAM_VIR_MIC_2_X 113
#define PARAM_VIR_MIC_2_Z 114
#define PARAM_VIR_BLEND 115
#define PARAM_CABSIM_BYPASS 117
#define GLOBAL_AMP_BYPASS 118
#define GLOBAL_DSP_BYPASS 119