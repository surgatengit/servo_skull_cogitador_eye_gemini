// SPDX-License-Identifier: Apache-2.0

#include "app_modules.h"

#include <stdio.h>
#include <string.h>

#include "esp_check.h"
#include "esp_log.h"
#include "mosaico_module_mgr.h"
#include "sdkconfig.h"

static const char *TAG = "app_modules";

/* How Cogitador names each official module type and what Co can do with it. */
typedef struct {
    uint8_t type;
    const char *label;   /* status line, upper case */
    const char *spoken;  /* what Co says */
    const char *use;     /* what Co can do with it, NULL = nothing yet */
} module_kind_t;

static const module_kind_t KINDS[] = {
    { MOSAICO_BOARD_TYPE_CAMERA, "CÁMARA", "la cámara",
#if CONFIG_COGITADOR_CAMERA
      "puedes hacer fotos con capturar_imagen"
#else
      NULL
#endif
    },
    { MOSAICO_BOARD_TYPE_INTERACT, "INTERACCIÓN",
      "el módulo de interacción (dos botones, sensor de movimiento, sensor de luz, seis LED y "
      "emisor de infrarrojos)", "puedes encender sus seis LED con animar_luces" },
    { MOSAICO_BOARD_TYPE_RELAY, "RELÉS", "el módulo de relés", NULL },
    { MOSAICO_BOARD_TYPE_MATRIX_LED, "MATRIZ LED", "la matriz de LED", NULL },
    { MOSAICO_BOARD_TYPE_THERMAL, "TÉRMICA", "la cámara térmica", NULL },
    { MOSAICO_BOARD_TYPE_TOF, "DISTANCIA", "el sensor de distancia", NULL },
    { MOSAICO_BOARD_TYPE_HANDLE, "MANDO", "el mando con joystick", NULL },
    { MOSAICO_BOARD_TYPE_SENSOR, "SENSOR", "un módulo de sensores", NULL },
    { MOSAICO_BOARD_TYPE_IO_EXP, "E/S", "un módulo de expansión de entradas y salidas", NULL },
};

static const mosaico_module_mgr_slot_t MGR_SLOT[APP_MODULE_SLOT_COUNT] = {
    MOSAICO_MODULE_MGR_SLOT_LEFT,
    MOSAICO_MODULE_MGR_SLOT_RIGHT,
};

static struct {
    bool started;
    app_modules_changed_cb_t cb;
    void *ctx;
    mosaico_module_subscription_t subscription;
} s;

static const module_kind_t *kind_of(uint8_t type)
{
    for (size_t i = 0; i < sizeof(KINDS) / sizeof(KINDS[0]); ++i) {
        if (KINDS[i].type == type) {
            return &KINDS[i];
        }
    }
    return NULL;
}

static app_module_info_t to_info(const mosaico_module_mgr_info_t *mgr)
{
    app_module_info_t info = { .state = APP_MODULE_CHECKING };
    if (mgr->presence == MOSAICO_MODULE_PRESENCE_ABSENT) {
        info.state = APP_MODULE_EMPTY;
    } else if (mgr->presence == MOSAICO_MODULE_PRESENCE_PRESENT) {
        if (mgr->descriptor_state == MOSAICO_MODULE_DESCRIPTOR_VALID) {
            info.state = APP_MODULE_IDENTIFIED;
            info.board_type = mgr->eeprom.board_type;
            /* board_name is not guaranteed to be null-terminated. */
            memcpy(info.name, mgr->eeprom.board_name, sizeof(mgr->eeprom.board_name));
            info.name[sizeof(mgr->eeprom.board_name)] = '\0';
        } else if (mgr->descriptor_state == MOSAICO_MODULE_DESCRIPTOR_INVALID) {
            info.state = APP_MODULE_UNKNOWN;
        }
    }
    return info;
}

app_module_info_t app_modules_get(app_module_slot_t slot)
{
    mosaico_module_mgr_info_t mgr;
    if (slot >= APP_MODULE_SLOT_COUNT || mosaico_module_mgr_get_info(MGR_SLOT[slot], &mgr) != ESP_OK) {
        return (app_module_info_t){ .state = APP_MODULE_CHECKING };
    }
    return to_info(&mgr);
}

/* Manager event task: forward only settled contents, like the BSP module_slot_scan
 * example (a module that is present but still being read is not news yet). */
static void on_module_event(const mosaico_module_mgr_event_t *event, void *user_data)
{
    (void)user_data;
    if (!event || !(event->changes & (MOSAICO_MODULE_CHANGE_PRESENCE | MOSAICO_MODULE_CHANGE_DESCRIPTOR))) {
        return;
    }
    const app_module_info_t info = to_info(&event->info);
    if (info.state == APP_MODULE_CHECKING) {
        return;
    }
    const app_module_slot_t slot = event->info.slot == MOSAICO_MODULE_MGR_SLOT_RIGHT
                                   ? APP_MODULE_SLOT_RIGHT : APP_MODULE_SLOT_LEFT;
    const char *side = slot == APP_MODULE_SLOT_LEFT ? "left" : "right";
    if (info.state == APP_MODULE_IDENTIFIED) {
        ESP_LOGI(TAG, "%s slot: %s (%s)", side,
                 mosaico_module_mgr_type_to_name((mosaico_board_type_t)info.board_type), info.name);
    } else {
        ESP_LOGI(TAG, "%s slot: %s", side, info.state == APP_MODULE_EMPTY ? "empty" : "unidentified module");
    }
    if (s.cb) {
        s.cb(slot, s.ctx);
    }
}

esp_err_t app_modules_start(app_modules_changed_cb_t cb, void *ctx)
{
    if (s.started) {
        return ESP_ERR_INVALID_STATE;
    }
    s.cb = cb;
    s.ctx = ctx;
    /* NULL = MOSAICO_MODULE_MGR_DEFAULT_CONFIG(), the configuration the camera
     * driver also asks for; a different one would make its init fail. */
    ESP_RETURN_ON_ERROR(mosaico_module_mgr_init(NULL), TAG, "module manager start failed");
    ESP_RETURN_ON_ERROR(mosaico_module_mgr_subscribe(on_module_event, NULL, &s.subscription), TAG,
                        "module manager subscribe failed");
    s.started = true;
    /* The manager does not replay the current state to new subscribers and an
     * empty slot at boot settles silently: app_modules_get() reads it live. */
    ESP_LOGI(TAG, "watching both module slots");
    return ESP_OK;
}

#define STATUS_MAX_CHARS 24

static size_t utf8_chars(const char *text)
{
    size_t n = 0;
    for (const unsigned char *p = (const unsigned char *)text; *p; ++p) {
        n += (*p & 0xC0) != 0x80; /* count lead bytes, not continuation bytes */
    }
    return n;
}

static const char *slot_label(app_module_slot_t slot)
{
    const app_module_info_t info = app_modules_get(slot);
    if (info.state == APP_MODULE_EMPTY) {
        return "VACÍA";
    }
    if (info.state == APP_MODULE_IDENTIFIED) {
        const module_kind_t *kind = kind_of(info.board_type);
        return kind ? kind->label : "MÓDULO";
    }
    return "?"; /* still being read, or an invalid descriptor */
}

int app_modules_find(uint8_t board_type)
{
    for (int slot = 0; slot < APP_MODULE_SLOT_COUNT; ++slot) {
        const app_module_info_t info = app_modules_get((app_module_slot_t)slot);
        if (info.state == APP_MODULE_IDENTIFIED && info.board_type == board_type) {
            return slot;
        }
    }
    return -1;
}

void app_modules_status_text(char *out, size_t out_size)
{
    if (!out || out_size == 0) {
        return;
    }
    const char *left = slot_label(APP_MODULE_SLOT_LEFT);
    const char *right = slot_label(APP_MODULE_SLOT_RIGHT);
    /* The status chord holds 24 characters; only two Interaction modules (25)
     * need the tight separator. */
    const bool tight = utf8_chars(left) + utf8_chars(right) + 3 > STATUS_MAX_CHARS;
    snprintf(out, out_size, tight ? "%s|%s" : "%s | %s", left, right);
}

static size_t append(char *out, size_t out_size, size_t used, const char *text)
{
    if (used >= out_size) {
        return used;
    }
    const int n = snprintf(out + used, out_size - used, "%s", text);
    if (n < 0) {
        return used;
    }
    const size_t room = out_size - used - 1;
    return used + ((size_t)n < room ? (size_t)n : room);
}

static size_t describe_slot(app_module_slot_t slot, char *out, size_t out_size, size_t used)
{
    const app_module_info_t info = app_modules_get(slot);
    used = append(out, out_size, used, slot == APP_MODULE_SLOT_LEFT ? "Ranura izquierda: "
                                                                    : " Ranura derecha: ");
    switch (info.state) {
    case APP_MODULE_EMPTY:
        return append(out, out_size, used, "vacía.");
    case APP_MODULE_UNKNOWN:
        return append(out, out_size, used, "hay un módulo, pero no se ha podido identificar.");
    case APP_MODULE_CHECKING:
        return append(out, out_size, used, "comprobando, todavía no se sabe.");
    case APP_MODULE_IDENTIFIED:
    default:
        break;
    }
    const module_kind_t *kind = kind_of(info.board_type);
    if (!kind) {
        used = append(out, out_size, used, "un módulo que Co no conoce");
        if (info.name[0]) {
            used = append(out, out_size, used, " (");
            used = append(out, out_size, used, info.name);
            used = append(out, out_size, used, ")");
        }
        return append(out, out_size, used, "; no puedes usarlo.");
    }
    used = append(out, out_size, used, kind->spoken);
    if (kind->type == MOSAICO_BOARD_TYPE_CAMERA && slot != APP_MODULE_SLOT_LEFT) {
        return append(out, out_size, used, "; en este lado no funciona: la cámara solo va en la "
                      "ranura izquierda.");
    }
    used = append(out, out_size, used, "; ");
    used = append(out, out_size, used, kind->use ? kind->use : "de momento no puedes usarlo");
    return append(out, out_size, used, ".");
}

size_t app_modules_describe(char *out, size_t out_size)
{
    if (!out || out_size == 0) {
        return 0;
    }
    out[0] = '\0';
    size_t used = describe_slot(APP_MODULE_SLOT_LEFT, out, out_size, 0);
    return describe_slot(APP_MODULE_SLOT_RIGHT, out, out_size, used);
}
