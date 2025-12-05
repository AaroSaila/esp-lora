#include <array>
#include <cstdio>
#include <cstring>
#include <sys/unistd.h>

#include "driver/uart.h"
#include "esp_log.h"
#include "freertos/portmacro.h"

#include "LoraController.h"
#include "constants.h"
#include "freertos/projdefs.h"

static const char* TAG = "LORA_CONTROLLER_CPP";

namespace Lora {

Controller::Controller(const uart_port_t uart_num, const uint8_t tx,
                       const uint8_t rx, const std::size_t inbound_queue_size,
                       const std::size_t outbound_queue_size,
                       const task_create_params_t task_params,
                       const TickType_t read_timeout,
                       const int uart_buffer_size
                       )
    : uart_num{uart_num}, tx{tx}, rx{rx},
      inbound_queue{
          xQueueCreate(inbound_queue_size, sizeof(Controller::command_t))},
      outbound_queue{xQueueCreate(outbound_queue_size, sizeof(output_t))},
      task_handle{nullptr}, uart_buffer_size{uart_buffer_size}, read_timeout{read_timeout} {
    if (this->inbound_queue == nullptr) {
        ESP_LOGE(TAG, "Failed to create inbound_queue.\n");
    }

    if (this->outbound_queue == nullptr) {
        ESP_LOGE(TAG, "Failed to create outbound_queue.\n");
    }

    TaskFunction_t task_function{Controller::task_starter};
    void* task_param{static_cast<void*>(this)};
    const BaseType_t task_res =
        xTaskCreate(task_function, task_params.name, task_params.stack_depth,
                    task_param, task_params.priority, task_params.handle);

    if (task_res != pdPASS) {
        ESP_LOGE(TAG, "Failed to create LoraController task.\n");
    }

    const int uart_queue_size{10};
    QueueHandle_t uart_queue;
    const int intr_alloc_flags{0};
    ESP_ERROR_CHECK(uart_driver_install(this->uart_num, this->uart_buffer_size,
                                        this->uart_buffer_size, uart_queue_size,
                                        &uart_queue, intr_alloc_flags));

    if (!uart_is_driver_installed(this->uart_num)) {
        ESP_LOGE(TAG, "UART driver is not installed.");
        vTaskDelete(nullptr);
    }

    ESP_ERROR_CHECK(uart_set_baudrate(uart_num, LORA_BAUDRATE));
    ESP_ERROR_CHECK(uart_set_word_length(uart_num, UART_DATA_8_BITS));
    ESP_ERROR_CHECK(uart_set_parity(uart_num, UART_PARITY_DISABLE));
    ESP_ERROR_CHECK(uart_set_stop_bits(uart_num, UART_STOP_BITS_1));
    ESP_ERROR_CHECK(
        uart_set_hw_flow_ctrl(uart_num, UART_HW_FLOWCTRL_DISABLE, 0));
    ESP_ERROR_CHECK(uart_set_mode(uart_num, UART_MODE_UART));

    ESP_ERROR_CHECK(uart_set_pin(uart_num, this->tx, this->rx,
                                 UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));

    this->disable_lowpower();
}

// static public
void Controller::task_starter(void* param) {
    Controller instance{*static_cast<Controller*>(param)};
    instance.task();
}

// public
QueueHandle_t Controller::get_outbound_queue() const {
    return this->outbound_queue;
};

// private
void Controller::task() {
    while (true) {
        std::array<char, 128> recv_data{0};
        command_t cmd{};
        output_t output{};

        xQueueReceive(this->inbound_queue, &cmd, portMAX_DELAY);
        switch (cmd.type) {
        case AT:
            ESP_LOGI(TAG, "Received command to set AT.\n");
            this->send_cmd("AT\r\n", recv_data.data(), recv_data.size());
            output = (output_t){
                .ok = std::strcmp(recv_data.data(), "+AT: OK\n") == 0};
            xQueueSendToBack(this->outbound_queue, &output, portMAX_DELAY);
            break;

        case DISABLE_LOWPOWER:
            this->send_cmd("\xFF\xFF\xFF\xFF""AT+LOWPOWER=AUTOOFF\r\n", recv_data.data(),
                           recv_data.size());
            output = (output_t){.ok = std::strcmp(recv_data.data(),
                                                  "+LOWPOWER: AUTOOFF\n") == 0};
            xQueueSendToBack(this->outbound_queue, &output, portMAX_DELAY);
            break;
        }
    }
}

void Controller::send_cmd(const char* cmd, char* res_buf,
                          const std::size_t res_buf_size) {
    const int write_len{
        uart_write_bytes(this->uart_num, cmd, std::strlen(cmd))};
    ESP_LOGD(TAG, "Wrote %d bytes: '%s'\n", write_len, cmd);

    const int read_len{uart_read_bytes(this->uart_num, res_buf,
                                       res_buf_size - 1, this->read_timeout)};
    res_buf[read_len] = '\0';
    ESP_LOGD(TAG, "Read %d bytes: '%s'\n", read_len, res_buf);
}

void Controller::disable_lowpower() {
    command_t cmd{.type = DISABLE_LOWPOWER};
    xQueueSendToBack(this->inbound_queue, &cmd, portMAX_DELAY);
}

void Controller::send_at() {
    command_t cmd = {.type = AT};
    xQueueSendToBack(this->inbound_queue, static_cast<void*>(&cmd),
                     portMAX_DELAY);
}
} // namespace Lora
