#pragma once

#include "esp_err.h"
#include "esp_wifi.h"
#include "esp_wifi_types.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    wifi_pkt_rx_ctrl_t rx_ctrl;
    float mean_amp;
    float phase_variance;
} csi_report_t;

esp_err_t csi_capture_init(void);
QueueHandle_t csi_capture_get_queue(void);

#ifdef __cplusplus
}
#endif
