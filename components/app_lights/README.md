# app_lights

Short light effects on the six WS2812 LEDs of the ESP-Mosaico Interaction module, through the
official BSP driver `mosaico_module_interact`.

## Effects

| Effect | What it does |
|---|---|
| `APP_LIGHTS_SPIN` | One light runs around the ring with a short tail, 100 ms per step |
| `APP_LIGHTS_PULSE` | All LEDs fade in and out together, 1.6 s per cycle |
| `APP_LIGHTS_RAINBOW` | Moving rainbow; the color is ignored |
| `APP_LIGHTS_FLASH` | 150 ms on, 150 ms off |
| `APP_LIGHTS_SOLID` | One steady color |

Effects last 1 ms to 30 s. Frames are 50 ms. The driver scales every color by the brightness
(1–255); a different brightness reopens the module. Co uses 8 (bajo), 64 (medio, default) or 160 (alto).

## Lifecycle

Like the camera, the module is held only while it is in use:

1. `app_lights_start()` sends the command to the lights task. That task opens the module
   (`mosaico_interact_open`, which claims the slot from the module manager) and answers the caller,
   so the caller knows whether the module answered. Discovery waits up to 1 s.
2. The task draws the effect. A new `app_lights_start()` replaces it at once, without closing.
3. At the end, or on `app_lights_stop()`, `mosaico_interact_close` turns the LEDs off, frees the RMT
   channel and returns the slot lease.

The buttons are opened in GPIO mode because they are unused here; this skips the touch setup.
The lights task (4 KiB, priority 3) is created on the first effect.

## In Cogitador

Co has the `animar_luces` function. Its parameters are `efecto` (giro, latido, arcoiris, destello,
fijo, apagar), `color` (rojo, ambar, verde, azul, blanco, morado; rojo by default), `segundos`
(1 to 30, 5 by default) and `brillo` (bajo, medio, alto; medio by default). The session finds
the module's slot with `app_modules_find()`; without the module, Co says so. The LED pin (GPIO38
on the right slot, GPIO15 on the left) is not an audio pin.

**Voice quality (2026-12-19):** once, Co's voice sounded degraded while a 5 s rainbow ran, with 0
playback underruns, so it was not network or buffering. A later 10 s rainbow at medium brightness,
with Co telling a long story, sounded fine. If it comes back, compare `brillo` bajo and alto to tell
an electrical cause (LED current on the supply) from a software one (RMT, ADC or GPIO set up by
the driver).

**Memory:** linking the driver costs about 5 KB of internal RAM, and the lights task keeps 4 KiB
after the first effect. After a session with lights, the largest free internal block at rest was
40 KB (63 KB before modules and lights), with no allocation failures.
