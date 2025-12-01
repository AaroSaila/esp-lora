#include "driver/uart.h"
#include "esp_log.h"
#include "freertos/portmacro.h"
#include "freertos/projdefs.h"

#include "MainController.h"

static const char* TAG { "MAIN_CONTROLLER_CPP" };

MainController::MainController(
    const configSTACK_DEPTH_TYPE task_stack_size,
    const UBaseType_t task_priority,
    const std::shared_ptr<Lora::Controller> lora)
    : lora { lora } {

    void* task_param { static_cast<void*>(this) };
    const BaseType_t task_res { xTaskCreate(
        MainController::task_starter,
        "MainController",
        task_stack_size,
        task_param,
        task_priority,
        &this->task_handle) };

    if (task_res != pdPASS) {
        ESP_LOGE(TAG, "Failed to create MainController task.\n");
    }
}

// static public
void MainController::task_starter(void* param) {
    MainController instance { *static_cast<MainController*>(param) };
    instance.task();
}

// private
void MainController::task() {
    QueueHandle_t lora_queue { this->lora->get_outbound_queue() };

    this->lora->send_at();
    char* lora_res{};
    xQueueReceive(lora_queue, static_cast<void*>(&lora_res), portMAX_DELAY);
    ESP_LOGI(TAG, "Received msg from lora controller: '%s'\n", lora_res);
    std::free(lora_res);
    lora_res = nullptr;

    vTaskDelete(nullptr);
}
