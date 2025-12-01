#ifndef MAIN_CONTROLLER_H_
#define MAIN_CONTROLLER_H_

#include <memory>

#include "FreeRTOSConfig.h"
#include "LoraController.h"
#include "driver/uart.h"
#include "freertos/portmacro.h"

class MainController {
public:
    MainController(
        const configSTACK_DEPTH_TYPE task_stack_size,
        const UBaseType_t task_priority,
        const std::shared_ptr<Lora::Controller> lora);

    static void task_starter(void* param);
private:
    TaskHandle_t task_handle;
    const std::shared_ptr<Lora::Controller> lora;

    void task();
};

#endif // MAIN_CONTROLLER_H_
