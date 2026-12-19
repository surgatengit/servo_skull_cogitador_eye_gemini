# app_modules

Reports what sits in each ESP-Mosaico module slot (left and right), using the official
`mosaico_module_mgr` from the BSP the way the BSP `module_slot_scan` example does.

## How it works

- Every official module carries an EEPROM descriptor (type, id, name, CRCs). The left slot
  answers at 0x50 and the right slot at 0x51 on the shared subboard I2C bus.
- `app_modules_start()` starts the manager at boot with the default configuration (scan every
  250 ms, 3 matching probes before a change counts) and subscribes to its events. The camera
  driver calls `mosaico_module_mgr_init(NULL)` too; with the same configuration that call is
  idempotent, so both share one manager.
- The callback runs on the manager event task. It only forwards settled contents: a module
  identified, a module with an invalid descriptor, or an empty slot. A module that is present
  but still being read is not reported yet.
- The manager does not replay the current state to new subscribers, and an empty slot at boot
  settles silently. `app_modules_get()` therefore reads the live snapshot with
  `mosaico_module_mgr_get_info()` instead of keeping a cache.

## In Cogitador

- Each change shows both slots on the status line for 3 s, left first: `CÁMARA | INTERACCIÓN`,
  `VACÍA | RELÉS` (`?` while a slot is being read). Modules found at boot show up the same way
  about half a second after start; the two boot events arrive 20 ms apart, so one notice per slot
  would hide the first.
- Co has the `consultar_modulos` function. It returns a Spanish sentence for both slots and what
  Co can do with each module: photos with the camera (left slot only) and LED effects with the
  Interaction module (`animar_luces`, see `app_lights`). `app_modules_find()` gives the slot of a
  module type.
- The camera keeps claiming the left slot through the manager (`mosaico_camera_new`), so it is
  never driven when another module or no module is there.

## Cost

Two manager tasks of 4 KiB each in internal RAM, from boot instead of from the first photo.

## Hot-plug

The manager handles modules plugged or removed while running. Even so, connect and remove
modules with Cogitador switched off: one hot-plug on 2026-12-19 left Wi-Fi unable to find the
access point until a power cycle.
