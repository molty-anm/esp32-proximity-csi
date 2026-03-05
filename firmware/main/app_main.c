#include "sdkconfig.h"

#include <stdio.h>

#include "esp_err.h"
#include "esp_log.h"
#include "nvs_flash.h"

#include "csi_capture.h"
#include "signal_processing.h"
#include "proximity.h"
#include "logging.h"

static const char *TAG = "esp32_csi_robot";

static void log_error(const char *stage, esp_err_t err)
{
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "%s failed (%s)", stage, esp_err_to_name(err));
    }
}

void app_main(void)
{
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);

    err = csi_capture_init();
    log_error("CSI capture init", err);
    if (err != ESP_OK) {
        return;
    }

    err = signal_processing_init(csi_capture_get_queue());
    log_error("Signal processing init", err);
    if (err != ESP_OK) {
        return;
    }

    err = proximity_init(signal_processing_get_output_queue());
    log_error("Proximity init", err);
    if (err != ESP_OK) {
        return;
    }

    err = logging_init(proximity_get_queue());
    log_error("Logging init", err);
    if (err != ESP_OK) {
        return;
    }

    ESP_LOGI(TAG, "CSI proximity pipeline started (100 Hz target)");
}
