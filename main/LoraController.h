#ifndef LORA_CONTROLLER_H_
#define LORA_CONTROLLER_H_

#include <cstdint>

#include "driver/uart.h"
#include "task_create_params_t.h"

namespace Lora {

class Controller {
public:
    enum command_type {
        AT
    };

    struct command_t {
        command_type type;
    };

    Controller(
        const uart_port_t uart_num,
        const uint8_t tx,
        const uint8_t rx,
        const std::size_t inbound_queue_size,
        const std::size_t outbound_queue_size,
        const task_create_params_t task_params,
        const int uart_buffer_size = 2048);

    static void task_starter(void* param);

    QueueHandle_t get_outbound_queue() const;
    void send_at();

private:
    const uart_port_t uart_num;
    const uint8_t tx;
    const uint8_t rx;
    QueueHandle_t inbound_queue;
    QueueHandle_t outbound_queue;
    const TaskHandle_t task_handle;
    const int uart_buffer_size;

    void task();
};
}

#endif // LORA_CONTROLLER_H_
