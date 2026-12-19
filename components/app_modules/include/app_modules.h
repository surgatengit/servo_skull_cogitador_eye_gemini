// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/** The two module slots of the CoreBoard. */
typedef enum {
    APP_MODULE_SLOT_LEFT = 0,
    APP_MODULE_SLOT_RIGHT,
    APP_MODULE_SLOT_COUNT,
} app_module_slot_t;

/** What a slot holds, as the BSP module manager last saw it. */
typedef enum {
    APP_MODULE_CHECKING = 0,  /**< Not settled yet (first scans after boot or a change). */
    APP_MODULE_EMPTY,         /**< Nothing answers in the slot. */
    APP_MODULE_IDENTIFIED,    /**< A module with a valid EEPROM descriptor. */
    APP_MODULE_UNKNOWN,       /**< Something answers but its descriptor is invalid. */
} app_module_state_t;

typedef struct {
    app_module_state_t state;
    uint8_t board_type;   /**< mosaico_board_type_t when IDENTIFIED, else 0. */
    char name[33];        /**< Descriptor board name when IDENTIFIED, else "". */
} app_module_info_t;

/** Called from the module manager event task when a slot settles on new contents
 * (a module identified, an unknown module, or the slot emptied). Must not block. */
typedef void (*app_modules_changed_cb_t)(app_module_slot_t slot, void *ctx);

/** Start the official module manager (mosaico_module_mgr, default configuration)
 * and subscribe to its events. Singleton; call once at boot. cb may be NULL.
 * The camera driver shares the same manager (its init call is idempotent). */
esp_err_t app_modules_start(app_modules_changed_cb_t cb, void *ctx);

/** Latest snapshot of a slot; callable from any task. CHECKING before start. */
app_module_info_t app_modules_get(app_module_slot_t slot);

/** Both slots for the status line, left first: "CÁMARA | INTERACCIÓN", "VACÍA | RELÉS".
 * At most 24 characters (the separator tightens for the longest pair); "?" while a slot
 * is being read. */
void app_modules_status_text(char *out, size_t out_size);

/** First slot (APP_MODULE_SLOT_LEFT first) holding an identified module of this
 * mosaico_board_type_t, or -1. */
int app_modules_find(uint8_t board_type);

/** Spanish sentence for Co describing both slots and what Co can do with them.
 * Returns the length written (truncated to out_size - 1). */
size_t app_modules_describe(char *out, size_t out_size);

#ifdef __cplusplus
}
#endif
