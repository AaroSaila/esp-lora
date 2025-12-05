#ifndef LORA_CONTROLLER_H_
#define LORA_CONTROLLER_H_

#include <cstdint>

#include "driver/uart.h"
#include "portmacro.h"
#include "task_create_params_t.h"

namespace Lora {

class Controller {
public:
    enum command_type {
        AT,
        DISABLE_LOWPOWER
    };

    struct command_t {
        command_type type;
    };

    struct output_t {
        bool ok;
    };

    Controller(
        const uart_port_t uart_num,
        const uint8_t tx,
        const uint8_t rx,
        const std::size_t inbound_queue_size,
        const std::size_t outbound_queue_size,
        const task_create_params_t task_params,
        const TickType_t read_timeout = 1000,
        const int uart_buffer_size = 2048
        );

    static void task_starter(void* param);

    QueueHandle_t get_outbound_queue() const;
    void send_at();
    void disable_lowpower();

private:
    const uart_port_t uart_num;
    const uint8_t tx;
    const uint8_t rx;
    QueueHandle_t inbound_queue;
    QueueHandle_t outbound_queue;
    const TaskHandle_t task_handle;
    const int uart_buffer_size;
    const TickType_t read_timeout;

    void task();
    void send_cmd(const char* cmd, char* res_buf, const std::size_t res_buf_size);
};
}

#endif // LORA_CONTROLLER_H_
