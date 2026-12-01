#pragma once
#include "esp_err.h"
esp_err_t pedalboard_ir_upload(const char* request);
esp_err_t pedalboard_ir_download(const char* request);
esp_err_t pedalboard_ir_list(char* request);
