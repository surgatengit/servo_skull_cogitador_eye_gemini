// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Effects for the six WS2812 LEDs of the Interaction module. */
typedef enum {
    APP_LIGHTS_SPIN = 0,  /**< One light runs around the ring with a short tail. */
    APP_LIGHTS_PULSE,     /**< All LEDs fade in and out together. */
    APP_LIGHTS_RAINBOW,   /**< Moving rainbow; the color is ignored. */
    APP_LIGHTS_FLASH,     /**< Fast on/off blinking. */
    APP_LIGHTS_SOLID,     /**< One steady color. */
} app_lights_effect_t;

typedef struct {
    uint8_t r;
    uint8_t g;
    uint8_t b;
} app_lights_color_t;

#define APP_LIGHTS_MAX_MS  (30 * 1000)

/** Run an effect on the Interaction module in the given slot (0 left, 1 right) for
 * duration_ms (1 ms to APP_LIGHTS_MAX_MS) at brightness 1-255 (the driver scales every
 * color by it; a change of brightness reopens the module). Claims the module through the official
 * driver, animates on its own task and releases the module when it ends. A new call
 * replaces the running effect. Blocks until the module is open (up to about 1 s).
 * @return ESP_OK, ESP_ERR_NOT_FOUND (no Interaction module answered), ESP_ERR_INVALID_ARG,
 *         ESP_ERR_TIMEOUT or the driver error. */
esp_err_t app_lights_start(int slot, app_lights_effect_t effect, app_lights_color_t color,
                           uint8_t brightness, uint32_t duration_ms);

/** Turn the LEDs off and release the module. ESP_OK also when nothing was running. */
esp_err_t app_lights_stop(void);

/** True while an effect is running. */
bool app_lights_running(void);

#ifdef __cplusplus
}
#endif
