#ifndef TASK_CREATE_PARAMS_T_
#define TASK_CREATE_PARAMS_T_

#include "FreeRTOSConfig.h"
#include "driver/uart.h"
#include "freertos/portmacro.h"

struct task_create_params_t {
    const char* name;
    const configSTACK_DEPTH_TYPE stack_depth;
    void* param;
    UBaseType_t priority;
    TaskHandle_t* handle;
};

#endif // TASK_CREATE_PARAMS_T_
