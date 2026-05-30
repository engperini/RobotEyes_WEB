#include <stdio.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_err.h"
#include "esp_log.h"

#include "roboeyes_engine.h"
#include "roboeyes_renderer_oled.h"

static const char *TAG = "ROBO_EYES";

static void eyes_demo_task(void *arg) {
    const int dt = 30;

    roboeyes_set_autoblinker(true, 3, 2);
    roboeyes_set_idle_mode(true, 2, 2);
    roboeyes_set_curiosity(true);

    while (1) {
        roboeyes_set_mood(ROBOEYES_DEFAULT);
        for (int i = 0; i < 120; i++) {
            roboeyes_update(dt);
            roboeyes_renderer_present(roboeyes_get_state());
            vTaskDelay(pdMS_TO_TICKS(dt));
        }

        roboeyes_set_mood(ROBOEYES_HAPPY);
        roboeyes_anim_laugh();
        for (int i = 0; i < 100; i++) {
            roboeyes_update(dt);
            roboeyes_renderer_present(roboeyes_get_state());
            vTaskDelay(pdMS_TO_TICKS(dt));
        }

        roboeyes_set_mood(ROBOEYES_ANGRY);
        roboeyes_anim_confused();
        for (int i = 0; i < 100; i++) {
            roboeyes_update(dt);
            roboeyes_renderer_present(roboeyes_get_state());
            vTaskDelay(pdMS_TO_TICKS(dt));
        }

        roboeyes_set_mood(ROBOEYES_TIRED);
        roboeyes_set_sweat(true);
        for (int i = 0; i < 100; i++) {
            roboeyes_update(dt);
            roboeyes_renderer_present(roboeyes_get_state());
            vTaskDelay(pdMS_TO_TICKS(dt));
        }
        roboeyes_set_sweat(false);

        roboeyes_set_mood(ROBOEYES_DEFAULT);
        roboeyes_set_idle_mode(false, 0, 0);
        roboeyes_set_left_size(44, 36);
        roboeyes_set_right_size(24, 28);
        roboeyes_set_space_between(4);
        roboeyes_set_position(ROBOEYES_CENTER);
        for (int i = 0; i < 80; i++) {
            roboeyes_update(dt);
            roboeyes_renderer_present(roboeyes_get_state());
            vTaskDelay(pdMS_TO_TICKS(dt));
        }

        roboeyes_blink(true, false);
        for (int i = 0; i < 40; i++) {
            roboeyes_update(dt);
            roboeyes_renderer_present(roboeyes_get_state());
            vTaskDelay(pdMS_TO_TICKS(dt));
        }

        roboeyes_set_width(36, 36);
        roboeyes_set_height(36, 36);
        roboeyes_set_space_between(10);
        roboeyes_set_idle_mode(true, 2, 2);
    }
}

void app_main(void) {
    ESP_LOGI(TAG, "Starting RobotEyes_WEB refactor base");

    ESP_ERROR_CHECK(roboeyes_renderer_init());

    roboeyes_begin(128, 64, 50);
    roboeyes_set_width(36, 36);
    roboeyes_set_height(36, 36);
    roboeyes_set_border_radius(8, 8);
    roboeyes_set_space_between(10);
    roboeyes_set_mood(ROBOEYES_DEFAULT);

    xTaskCreate(
        eyes_demo_task,
        "eyes_demo_task",
        8192,
        NULL,
        5,
        NULL
    );
}
