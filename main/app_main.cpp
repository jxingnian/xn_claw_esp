#include "app_config.hpp"
#include "app_context.hpp"
#include "app_state_machine.hpp"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

extern "C" void app_main(void) {
    AppContext context;
    context.config = load_app_config();
    AppStateMachine machine(context);

    machine.start();

    while (true) {
        machine.step();
        vTaskDelay(pdMS_TO_TICKS(200));
    }
}
