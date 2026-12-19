// SPDX-License-Identifier: Apache-2.0

#include "app_lights.h"

#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "mosaico_module_interact.h"

static const char *TAG = "app_lights";

#define FRAME_MS          50
#define TASK_STACK        4096
#define TASK_PRIORITY     3       /* below audio and the session */
#define ACK_TIMEOUT_MS    3000    /* driver discovery is 1 s, plus setup */
#define DISCOVERY_MS      1000    /* app_modules already saw the module */
#define PULSE_FRAMES      32      /* 1.6 s per fade in and out */
#define SPIN_STEP_FRAMES  2       /* 100 ms per position */
#define FLASH_FRAMES      3       /* 150 ms on, 150 ms off */

typedef enum { CMD_START, CMD_STOP } cmd_kind_t;

typedef struct {
    cmd_kind_t kind;
    uint32_t seq;
    int slot;
    uint8_t brightness;
    app_lights_effect_t effect;
    app_lights_color_t color;
    uint32_t duration_ms;
} cmd_t;

static struct {
    SemaphoreHandle_t api_lock;  /* one caller at a time */
    SemaphoreHandle_t ack;
    QueueHandle_t queue;         /* length 1, overwritten: the newest command wins */
    TaskHandle_t task;
    uint32_t seq;
    volatile uint32_t ack_seq;
    volatile esp_err_t ack_result;
    volatile bool running;
    /* Owned by the lights task. */
    mosaico_interact_handle_t interact;
    int open_slot;
    uint8_t open_brightness;
    uint8_t led_count;
} s = { .open_slot = -1 };

static void acknowledge(uint32_t seq, esp_err_t result)
{
    s.ack_result = result;
    s.ack_seq = seq;
    xSemaphoreGive(s.ack);
}

static void close_module(void)
{
    if (!s.interact) {
        return;
    }
    /* close turns the LEDs off, frees the RMT channel and returns the slot lease. */
    const esp_err_t err = mosaico_interact_close(s.interact);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "close failed (%s)", esp_err_to_name(err));
    }
    s.interact = NULL;
    s.open_slot = -1;
}

static esp_err_t open_module(int slot, uint8_t brightness)
{
    if (s.interact && s.open_slot == slot && s.open_brightness == brightness) {
        return ESP_OK;
    }
    close_module();
    mosaico_interact_config_t config = MOSAICO_INTERACT_DEFAULT_CONFIG();
    config.slot = slot == 1 ? MOSAICO_MODULE_MGR_SLOT_RIGHT : MOSAICO_MODULE_MGR_SLOT_LEFT;
    config.discovery_timeout_ms = DISCOVERY_MS;
    config.button_mode = MOSAICO_INTERACT_BUTTON_MODE_GPIO; /* buttons unused: skip touch setup */
    config.led_brightness = brightness;
    esp_err_t err = mosaico_interact_open(&config, &s.interact);
    if (err != ESP_OK) {
        s.interact = NULL;
        return err == ESP_ERR_TIMEOUT ? ESP_ERR_NOT_FOUND : err;
    }
    mosaico_interact_info_t info;
    s.led_count = mosaico_interact_get_info(s.interact, &info) == ESP_OK && info.led_count
                  ? info.led_count : MOSAICO_INTERACT_LED_COUNT;
    if (s.led_count > MOSAICO_INTERACT_LED_COUNT) {
        s.led_count = MOSAICO_INTERACT_LED_COUNT;
    }
    s.open_slot = slot;
    s.open_brightness = brightness;
    return ESP_OK;
}

static mosaico_interact_rgb_t scaled(app_lights_color_t c, uint32_t level)
{
    return (mosaico_interact_rgb_t){
        .r = (uint8_t)(c.r * level / 255U),
        .g = (uint8_t)(c.g * level / 255U),
        .b = (uint8_t)(c.b * level / 255U),
    };
}

/* Hue 0-359 at full saturation and value. */
static mosaico_interact_rgb_t hue_to_rgb(uint32_t hue)
{
    const uint32_t sector = (hue % 360U) / 60U;
    const uint8_t rise = (uint8_t)(((hue % 60U) * 255U) / 60U);
    const uint8_t fall = (uint8_t)(255U - rise);
    switch (sector) {
    case 0: return (mosaico_interact_rgb_t){ 255, rise, 0 };
    case 1: return (mosaico_interact_rgb_t){ fall, 255, 0 };
    case 2: return (mosaico_interact_rgb_t){ 0, 255, rise };
    case 3: return (mosaico_interact_rgb_t){ 0, fall, 255 };
    case 4: return (mosaico_interact_rgb_t){ rise, 0, 255 };
    default: return (mosaico_interact_rgb_t){ 255, 0, fall };
    }
}

static void render(const cmd_t *cmd, uint32_t frame)
{
    mosaico_interact_rgb_t leds[MOSAICO_INTERACT_LED_COUNT] = { 0 };
    const uint32_t n = s.led_count;
    switch (cmd->effect) {
    case APP_LIGHTS_SPIN: {
        const uint32_t head = (frame / SPIN_STEP_FRAMES) % n;
        leds[head] = scaled(cmd->color, 255);
        leds[(head + n - 1) % n] = scaled(cmd->color, 70);
        leds[(head + n - 2) % n] = scaled(cmd->color, 15);
        break;
    }
    case APP_LIGHTS_PULSE: {
        const uint32_t phase = frame % PULSE_FRAMES;
        const uint32_t half = PULSE_FRAMES / 2U;
        const uint32_t ramp = phase < half ? phase : PULSE_FRAMES - phase;
        const uint32_t level = 20U + (235U * ramp) / half;
        for (uint32_t i = 0; i < n; ++i) {
            leds[i] = scaled(cmd->color, level);
        }
        break;
    }
    case APP_LIGHTS_RAINBOW:
        for (uint32_t i = 0; i < n; ++i) {
            leds[i] = hue_to_rgb(i * (360U / n) + frame * 12U);
        }
        break;
    case APP_LIGHTS_FLASH:
        if ((frame / FLASH_FRAMES) % 2U == 0) {
            for (uint32_t i = 0; i < n; ++i) {
                leds[i] = scaled(cmd->color, 255);
            }
        }
        break;
    case APP_LIGHTS_SOLID:
    default:
        if (frame > 0) {
            return; /* already showing */
        }
        for (uint32_t i = 0; i < n; ++i) {
            leds[i] = scaled(cmd->color, 255);
        }
        break;
    }
    const esp_err_t err = mosaico_interact_led_write(s.interact, leds, n);
    if (err != ESP_OK && frame == 0) {
        ESP_LOGW(TAG, "LED write failed (%s)", esp_err_to_name(err));
    }
}

static void lights_task(void *arg)
{
    (void)arg;
    cmd_t cmd;
    for (;;) {
        (void)xQueueReceive(s.queue, &cmd, portMAX_DELAY);
        bool have_cmd = true;
        while (have_cmd) {
            have_cmd = false;
            if (cmd.kind == CMD_STOP) {
                close_module();
                s.running = false;
                acknowledge(cmd.seq, ESP_OK);
                break;
            }
            const esp_err_t err = open_module(cmd.slot, cmd.brightness);
            s.running = err == ESP_OK;
            acknowledge(cmd.seq, err);
            if (err != ESP_OK) {
                ESP_LOGW(TAG, "Interaction module unavailable (%s)", esp_err_to_name(err));
                break;
            }
            ESP_LOGI(TAG, "effect %d color %u,%u,%u brightness %u for %lu ms", (int)cmd.effect,
                     cmd.color.r, cmd.color.g, cmd.color.b, cmd.brightness,
                     (unsigned long)cmd.duration_ms);
            const int64_t end_us = esp_timer_get_time() + (int64_t)cmd.duration_ms * 1000;
            for (uint32_t frame = 0; esp_timer_get_time() < end_us; ++frame) {
                render(&cmd, frame);
                cmd_t next;
                if (xQueueReceive(s.queue, &next, pdMS_TO_TICKS(FRAME_MS)) == pdTRUE) {
                    cmd = next;      /* replaced or stopped: handle it now */
                    have_cmd = true;
                    break;
                }
            }
            if (!have_cmd) {
                close_module();
                s.running = false;
                ESP_LOGI(TAG, "effect finished; module released");
            }
        }
    }
}

static esp_err_t ensure_task(void)
{
    if (s.task) {
        return ESP_OK;
    }
    s.api_lock = s.api_lock ? s.api_lock : xSemaphoreCreateMutex();
    s.ack = s.ack ? s.ack : xSemaphoreCreateBinary();
    s.queue = s.queue ? s.queue : xQueueCreate(1, sizeof(cmd_t));
    if (!s.api_lock || !s.ack || !s.queue) {
        return ESP_ERR_NO_MEM;
    }
    return xTaskCreate(lights_task, "app_lights", TASK_STACK, NULL, TASK_PRIORITY, &s.task) == pdPASS
           ? ESP_OK : ESP_ERR_NO_MEM;
}

static esp_err_t send(cmd_t *cmd)
{
    xSemaphoreTake(s.api_lock, portMAX_DELAY);
    cmd->seq = ++s.seq;
    (void)xQueueOverwrite(s.queue, cmd);
    esp_err_t result = ESP_ERR_TIMEOUT;
    const TickType_t deadline = xTaskGetTickCount() + pdMS_TO_TICKS(ACK_TIMEOUT_MS);
    for (;;) {
        const TickType_t now = xTaskGetTickCount();
        if ((int32_t)(deadline - now) <= 0 ||
                xSemaphoreTake(s.ack, deadline - now) != pdTRUE) {
            break;
        }
        if (s.ack_seq == cmd->seq) { /* skip a late answer to an older command */
            result = s.ack_result;
            break;
        }
    }
    xSemaphoreGive(s.api_lock);
    return result;
}

esp_err_t app_lights_start(int slot, app_lights_effect_t effect, app_lights_color_t color,
                           uint8_t brightness, uint32_t duration_ms)
{
    if ((slot != 0 && slot != 1) || effect > APP_LIGHTS_SOLID || brightness == 0 || duration_ms == 0 ||
            duration_ms > APP_LIGHTS_MAX_MS) {
        return ESP_ERR_INVALID_ARG;
    }
    const esp_err_t err = ensure_task();
    if (err != ESP_OK) {
        return err;
    }
    cmd_t cmd = {
        .kind = CMD_START, .slot = slot, .brightness = brightness, .effect = effect,
        .color = color, .duration_ms = duration_ms,
    };
    return send(&cmd);
}

esp_err_t app_lights_stop(void)
{
    if (!s.task) {
        return ESP_OK;
    }
    cmd_t cmd = { .kind = CMD_STOP };
    return send(&cmd);
}

bool app_lights_running(void)
{
    return s.running;
}
