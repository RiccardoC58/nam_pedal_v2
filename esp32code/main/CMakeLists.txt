idf_component_register(SRCS "midi.cpp" "main.cpp"  
                     "../audio/s3_dsp_control.cpp" "../audio/s3_pcm_pack.S" 
                     "../drivers/usb_audio.cpp" 
                     "../drivers/usb_host_hooks.cpp" "../drivers/flash_storage.cpp" 
                        "../nam_audio/effects.cpp" "../nam_audio/processor.cpp" "../nam_audio/tuner.cpp" 
                        "../nam_audio/ir_wav.cpp" "../nam_audio/cabinet_ir.cpp" "../nam_audio/cabinet_fft64.S"

                        "../nam_audio/nam/nam_a2_full_s3_native.cpp"  "../nam_audio/nam/s3_native_fused_layer8.S" 
                    "../nam_audio/nam/s3_native_head16.S" "../nam_audio/nam/s3_quantize8_q24.S" 
                    "../nam_audio/nam/runtime_allocation_plan.c" "../nam_banks/bank_allocator.c"  "../diagnostics/heap_map.c"

                        "../storage/factory_presets.c" "../storage/model_import.cpp" "../storage/cabinet.cpp" "../storage/cabinet_files.cpp"
                            "../storage/nam_json.cpp" "../storage/model_catalog.c" "../storage/preset_json.c"   
                        "../storage/panel_presets.cpp" "../storage/sd_models.cpp"  
                        "../ui/controls.c" "../ui/task.cpp" "../ui/board_bridge.cpp"
                        "../third_party/cjson/cjson.c" "../third_party/usb/src/enum.c" "../third_party/usb/src/ext_hub.c" 
                        "../third_party/usb/src/ext_port.c" "../third_party/usb/src/hcd_dwc.c" "../third_party/usb/src/hub.c" 
                        "../third_party/usb/src/usb_helpers.c" "../third_party/usb/src/usb_private.c" "../third_party/usb/src/usb_host.c"
                        "../third_party/usb/src/usbh.c"   
                    "../USB_GUI/USB_Gui.cpp"

                        "../assets/volum-ampete-4-v30.namb.S" "../assets/presets.json.S" "../assets/models.bin.S"
                        "../assets/jester-dv77-sm57.wav.S" "../assets/jester-rockdriver-e606.wav.S" "../assets/jester-v30-sm57.wav.S"

                    INCLUDE_DIRS "."  "../" "./" "../nam_audio/nam" 

                    "../third_party/usb/include" "../third_party/usb/include/usb" "../third_party/usb/src" "../third_party/usb/private_include" "../third_party/cjson"
                    
        REQUIRES    freertos
                    nvs_flash
                    spi_flash
                    esp_timer
                    esp_driver_gpio
                    heap
                    esp_app_format
                    esp_mm
                    esp_hw_support
                    esp_system
                    usb
                    mbedtls
                    app_update
                    driver
                    spiffs
                #    fatfs
                #    wear_levelling

            )
    target_compile_definitions(${COMPONENT_LIB} PRIVATE COYOPEDAL_PEDAL_BLOCK_FRAMES=64 )



# 3. Associa i tre file binari alle partizioni del CSV
# Usiamo ${CMAKE_CURRENT_SOURCE_DIR} per definire il percorso assoluto in automatico
#esptool_py_flash_to_partition(flash  "models" "${CMAKE_CURRENT_SOURCE_DIR}/assets/models.bin.S")
#esptool_py_flash_to_partition(flash "presets" "${CMAKE_CURRENT_SOURCE_DIR}/assets/presets.json.S")
#esptool_py_flash_to_partition(flash "user_models" "${CMAKE_CURRENT_SOURCE_DIR}/assets/volum-ampete-4-v30.namb.S")


#spiffs_create_partition_image(storage sd_files FLASH_IN_PROJECT) #dopo la prima volta non riscrivo
# fatfs_create_spiflash_image(storage sd_files FLASH_IN_PROJECT)            