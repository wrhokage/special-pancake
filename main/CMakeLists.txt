idf_component_register(SRCS "main.c" 
                            "motor_logic.c" 
                            "transducer_adc.c" 
                            "ui/screens/screen_diagnostics.c"
                            "ui/screens/screen_operate.c"
                            "ui/screens/screen_startup.c"
                            "ui/screens/screen_menu.c"
                            "ui/screens/screen_calibration.c"
                              # ... (any other .c files you have)
                       INCLUDE_DIRS "."
                       # ADD esp_adc TO THE END OF THIS LINE
                       REQUIRES esp_lcd_ek79007 esp_lvgl_port esp_adc nvs_flash esp_wifi esp_event mqtt esp_http_server esp32_p4_wifi6_touch_lcd_7b)