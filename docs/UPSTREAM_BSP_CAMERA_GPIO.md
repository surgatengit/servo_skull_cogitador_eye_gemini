# Borrador de incidencia para `esp-mosaico/esp-mosaico-bsp`

Estado: **sin enviar** (lo decide el propietario). Texto en inglés, listo para pegar.

---

**Title:** `mosaico_module_camera`: "gpio: conflict found for GPIO[34/48/53]" on every camera reopen

**Version:** esp-mosaico-bsp `9221601` (also current `master` `aafebfd`), ESP-IDF `7b9cc1ac`, ESP32-S31,
SC101IOT CameraBoard V1.4 in the left slot.

**What happens.** Following the README lifecycle for each still
(`mosaico_camera_new → open → start_stream → get_frame → return_frame → stop_stream → close → del`),
the first capture after boot is clean, and every later `mosaico_camera_new()` logs:

```
W gpio: conflict found for GPIO[34]
W gpio: conflict found for GPIO[53]
W gpio: conflict found for GPIO[48]
```

Captures still work (tested many times, including after `esp_restart()` thanks to 6286e01).

**Why.** `camera_flash_force_off()` (GPIO34) and `initialize_video_device()` (CAM_RESET GPIO53,
CAM_PWDN GPIO48) configure these pins with `gpio_config(... GPIO_MODE_OUTPUT[_OD])`, which reserves
them (`esp_gpio_reserve`). `release_resources()` / `camera_hardware_release()` keep driving them
(RESET is deliberately held low after teardown) but never revoke the reservation, so the next
`gpio_config()` on the same pins reports a conflict.

**Suggestion.** Either keep the pins configured once per boot (skip `gpio_config()` when already
owned by this driver and only set levels), or call `gpio_reset_pin()` before reconfiguring, as
`mosaico_module_tof` already does for XSHUT. Keeping RESET asserted between captures argues for the
first option. The module manager README asks drivers to "stop and release peripheral resources
before returning the slot", so the reservation bookkeeping should follow the lease.

---

Contexto (Cogitador): la app lo resuelve por su cuenta sin tocar el BSP: tras `mosaico_camera_del()`
hace `gpio_reset_pin()` de 34/48/53 si hay una cámara en la ranura izquierda (`app_camera.c`). Si el
BSP lo corrige, ese paso se puede retirar. Conviene añadir a la incidencia que 48/53 son pines de la
ranura que comparten joystick, interact, relé, matriz LED y ToF, así que quedan forzados si se cambia
la cámara por otro módulo sin reiniciar.
