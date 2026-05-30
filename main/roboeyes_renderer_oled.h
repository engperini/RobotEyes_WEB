#pragma once

#include "esp_err.h"
#include "roboeyes_engine.h"

esp_err_t roboeyes_renderer_init(void);
void roboeyes_renderer_present(const RoboEyes *eyes);
