#include "signal_processing.h"

#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"

static const char *TAG = "signal_processing";
static QueueHandle_t s_output_queue = NULL;
static TaskHandle_t s_processing_task = NULL;

static void processing_task(void *arg)
{
    QueueHandle_t input_queue = (QueueHandle_t)arg;
    processed_csi_t sample;

    while (true) {
        if (xQueueReceive(input_queue, &sample.original, portMAX_DELAY) == pdTRUE) {
            sample.amplitude = sample.original.mean_amp;
            sample.phase = sample.original.phase_variance;
            if (s_output_queue) {
                xQueueSend(s_output_queue, &sample, 0);
            }
        }
    }
}

esp_err_t signal_processing_init(QueueHandle_t input_queue)
{
    if (input_queue == NULL) {
        ESP_LOGE(TAG, "Input queue is NULL");
        return ESP_ERR_INVALID_ARG;
    }

    if (s_output_queue == NULL) {
        s_output_queue = xQueueCreate(128, sizeof(processed_csi_t));
        if (s_output_queue == NULL) {
            ESP_LOGE(TAG, "Failed to create processing output queue");
            return ESP_ERR_NO_MEM;
        }
    }

    if (s_processing_task == NULL) {
        BaseType_t ok = xTaskCreate(processing_task,
                                     "signal_processing",
                                     4096,
                                     input_queue,
                                     tskIDLE_PRIORITY + 1,
                                     &s_processing_task);
        if (ok != pdPASS) {
            ESP_LOGE(TAG, "Failed to create processing task");
            return ESP_FAIL;
        }
    }

    return ESP_OK;
}

QueueHandle_t signal_processing_get_output_queue(void)
{
    return s_output_queue;
}
