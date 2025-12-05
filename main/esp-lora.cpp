#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>

#include "FreeRTOSConfig.h"
#include "driver/uart.h"
#include "esp_err.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h" // IWYU pragma: keep
#include "freertos/portmacro.h"
#include "freertos/projdefs.h"
#include "freertos/queue.h"
#include "hal/uart_types.h"

#include "MainController.h"
#include "LoraController.h"
#include "pins.h"
#include "task_create_params_t.h"

static const char* TAG = "ESP_LORA_CPP";

static void uart_task(void* param) {
    const int uart_buffer_size { 1024 * 2 };
    QueueHandle_t uart_queue;
    const uart_port_t uart_num { UART_NUM_1 };
    ESP_ERROR_CHECK(uart_driver_install(
        uart_num,
        uart_buffer_size,
        uart_buffer_size,
        10,
        &uart_queue,
        0));

    ESP_LOGI(TAG, "uart_is_driver_installed: %d\n", uart_is_driver_installed(uart_num));

    ESP_ERROR_CHECK(uart_set_baudrate(uart_num, 9600));
    ESP_ERROR_CHECK(uart_set_word_length(uart_num, UART_DATA_8_BITS));
    ESP_ERROR_CHECK(uart_set_parity(uart_num, UART_PARITY_DISABLE));
    ESP_ERROR_CHECK(uart_set_stop_bits(uart_num, UART_STOP_BITS_1));
    ESP_ERROR_CHECK(uart_set_hw_flow_ctrl(uart_num, UART_HW_FLOWCTRL_DISABLE, 0));
    ESP_ERROR_CHECK(uart_set_mode(uart_num, UART_MODE_UART));

    ESP_ERROR_CHECK(uart_set_pin(uart_num, UART_TX, UART_RX, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));

    const char* cmd { "AT+ID\r\n" };

    ESP_LOGI(TAG, "Writing data: '%s'\n", cmd);
    const int write_len { uart_write_bytes(uart_num, (void*) cmd, std::strlen(cmd)) };
    if (write_len == -1) {
        ESP_LOGE(TAG, "uart_write_bytes failed.\n");
        return;
    }

    ESP_LOGI(TAG, "Wrote %d bytes.\n", write_len);

    std::array<uint8_t, 128> data {};

    const size_t read_len = uart_read_bytes(uart_num, (void*) data.data(), data.size() - 1, pdMS_TO_TICKS(1000));
    if (read_len == -1) {
        ESP_LOGE(TAG, "uart_read_bytes failed.\n");
        return;
    }
    data[read_len] = '\0';
    ESP_LOGI(TAG, "------------------------------\n");
    ESP_LOGI(TAG, "Read data: '%s'\n", data.data());
    ESP_LOGI(TAG, "Read %zu bytes.\n", read_len);
    ESP_LOGI(TAG, "------------------------------\n");

    vTaskDelete(nullptr);
}

extern "C" void app_main() {
    ESP_LOGI(TAG, "boot esp-lora\n");

    // xTaskCreate(uart_task, "uart_task", 4096, nullptr, tskIDLE_PRIORITY + 1, nullptr);

    const std::size_t lora_inbound_queue_size { 5 };
    const std::size_t lora_outbound_queue_size { 5 };
    const task_create_params_t lora_task_params {
        .name = "LoraController",
        .stack_depth = 4096,
        .param = nullptr,
        .priority = tskIDLE_PRIORITY + 1,
        .handle = nullptr
    };
    const int lora_read_timeout { 500 };
    static Lora::Controller lora {
        UART_NUM_1,
        UART_TX,
        UART_RX,
        lora_inbound_queue_size,
        lora_outbound_queue_size,
        lora_task_params,
        lora_read_timeout
    };

    const configSTACK_DEPTH_TYPE main_controller_stack_size { 4096 };
    const UBaseType_t main_controller_task_priority { tskIDLE_PRIORITY + 1 };
    static MainController controller {
        main_controller_stack_size,
        main_controller_task_priority,
        std::shared_ptr<Lora::Controller>(&lora)
    };
}
