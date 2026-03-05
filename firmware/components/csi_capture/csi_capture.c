#include "sdkconfig.h"
#include "csi_capture.h"

#include <math.h>

#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "esp_wifi_types.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

static const char *TAG = "csi_capture";
static QueueHandle_t s_csi_queue;
static esp_event_handler_instance_t s_wifi_event_instance = NULL;

static void configure_csi(void);
static void wifi_csi_rx_cb(void *ctx, wifi_csi_info_t *info);
static void wifi_event_handler(void *arg, esp_event_base_t event_base, int32_t event_id, void *event_data);

esp_err_t csi_capture_init(void)
{
    if (s_csi_queue == NULL) {
        s_csi_queue = xQueueCreate(256, sizeof(csi_report_t));
        if (s_csi_queue == NULL) {
            ESP_LOGE(TAG, "Failed to create CSI queue");
            return ESP_ERR_NO_MEM;
        }
    }

    ESP_ERROR_CHECK(esp_netif_init());
    esp_netif_create_default_wifi_sta();
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));

    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT,
                                                        WIFI_EVENT_STA_START,
                                                        wifi_event_handler,
                                                        NULL,
                                                        &s_wifi_event_instance));

    ESP_ERROR_CHECK(esp_wifi_start());
    return ESP_OK;
}

QueueHandle_t csi_capture_get_queue(void)
{
    return s_csi_queue;
}

static void wifi_event_handler(void *arg, esp_event_base_t event_base, int32_t event_id, void *event_data)
{
    (void)arg;
    (void)event_base;
    (void)event_data;

    if (event_id == WIFI_EVENT_STA_START) {
        ESP_LOGI(TAG, "Wi-Fi started, configuring bandwidth/channel/CSI");
        ESP_ERROR_CHECK(esp_wifi_set_bandwidth(WIFI_IF_STA, WIFI_BW_HT40));
        ESP_ERROR_CHECK(esp_wifi_set_channel(CONFIG_CSI_CHANNEL, WIFI_SECOND_CHAN_NONE));
        ESP_ERROR_CHECK(esp_wifi_set_ps(WIFI_PS_NONE));
        configure_csi();
    }
}

static void configure_csi(void)
{
    static wifi_csi_config_t csi_config = {
        .lltf_en = true,
        .htltf_en = true,
        .stbc_htltf2_en = true,
        .ltf_merge_en = true,
        .channel_filter_en = true,
        .manu_scale = false,
        .shift = false,
    };

    ESP_ERROR_CHECK(esp_wifi_set_csi_config(&csi_config));
    ESP_ERROR_CHECK(esp_wifi_set_csi_rx_cb(wifi_csi_rx_cb, NULL));
    ESP_ERROR_CHECK(esp_wifi_set_csi(true));
}

static void wifi_csi_rx_cb(void *ctx, wifi_csi_info_t *info)
{
    (void)ctx;

    if (info == NULL || info->len < 2) {
        return;
    }

    csi_report_t report;
    report.rx_ctrl = info->rx_ctrl;

    float sum_amp = 0;
    float sum_phase = 0;
    float phase_sq = 0;
    int sample_pairs = info->len / 2;
    for (int i = 0; i < sample_pairs * 2; i += 2) {
        int16_t real = (int16_t)info->buf[i];
        int16_t imag = (int16_t)info->buf[i + 1];
        float amplitude = sqrtf((float)real * real + (float)imag * imag);
        sum_amp += amplitude;
        float phase = atan2f((float)imag, (float)real);
        sum_phase += phase;
        phase_sq += phase * phase;
    }

    if (sample_pairs > 0) {
        float mean_phase = sum_phase / sample_pairs;
        float variance = phase_sq / sample_pairs - mean_phase * mean_phase;
        report.mean_amp = sum_amp / sample_pairs;
        report.phase_variance = fmaxf(variance, 0.0f);
    } else {
        report.mean_amp = 0;
        report.phase_variance = 0;
    }

    if (s_csi_queue) {
        BaseType_t higher_prio = pdFALSE;
        xQueueSendFromISR(s_csi_queue, &report, &higher_prio);
        if (higher_prio == pdTRUE) {
            portYIELD_FROM_ISR();
        }
    }
}
