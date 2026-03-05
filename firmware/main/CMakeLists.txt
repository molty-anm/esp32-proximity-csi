idf_component_register(SRCS "app_main.c"
                    INCLUDE_DIRS "./"
                    REQUIRES csi_capture signal_processing proximity logging nvs_flash)
