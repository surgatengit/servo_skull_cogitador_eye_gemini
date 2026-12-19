# Módulos y hardware de Cogitador M-01

Ficha de lo que lleva el Cogitador y de lo que se ha **confirmado en el dispositivo** el 2026-12-19
(BSP oficial `9221601`, Vibe Mode 0.5.1). Lo que sale solo de leer el código del BSP lo marca
«(según el driver)». Los componentes de software están en la
[tabla del README](../README.md#componentes).

## Placa base

| Dato | Valor |
|---|---|
| Chip | ESP32-S31, Flash de 16 MB |
| Vibe Mode | 0.5.1. Se actualiza desde el menú del propio Vibe Mode (botón AI al encender) y **conserva Cogitador**. La web de Espressif pasa por el modo ROM y puede borrarlo todo |
| Contrato | `esp-mosaico/v2`, Recovery ABI 2, layout `mosaico-retained-test-2m-v2` |
| Pantalla | CO5300 480×480 por SPI3, DMA directo desde PSRAM (BSP `d9774e5`) |
| Audio | ES8311 en esclavo, bus I2S0 a 48 kHz con MCLK = 256 × LRCK. Pines: MCLK 54, BCLK 37, WS 49, DOUT 52, DIN 40 |
| Instalación | Solo `iris system-update --bundle` (ver [HANDOFF](HANDOFF.md)) |

## Ranuras de módulos

- Dos ranuras, **izquierda** y **derecha**. Cada módulo oficial lleva una EEPROM con su «carné»: tipo,
  identificador, nombre y CRC.
- Bus I2C de módulos: puerto 1, SDA GPIO0, SCL GPIO1. EEPROM de la izquierda en **0x50** (selección de
  dirección GPIO14 = 0) y de la derecha en **0x51** (GPIO39 = 1).
- Gestor oficial `mosaico_module_mgr`: lo arranca `app_modules` al encender. Mira las dos ranuras cada
  **250 ms** y da por bueno un cambio tras **3** lecturas iguales. Identifica los dos módulos unos
  0,5 s después de arrancar.
- En pantalla, cada cambio sale 3 s con las dos ranuras: `CÁMARA | INTERACCIÓN`. Co lo consulta con
  `consultar_modulos`.
- **Conecta y quita módulos con el Cogitador apagado.** El gestor admite hacerlo en marcha, pero una
  conexión en caliente dejó la Wi-Fi sin encontrar el punto de acceso hasta apagar y encender.

### Pines de cada ranura

El BSP nombra los pines por su posición en la ranura izquierda; `bsp_subboard_map_gpio()` da el de
la derecha.

| Posición | Izquierda | Derecha | Notas |
|---|---|---|---|
| H2 | 53 | 46 | |
| H4 | 48 | 47 | |
| H6 | 13 | 11 | |
| H8 | 12 | 10 | |
| H10 | 14 | 39 | Selección de dirección de la EEPROM |
| H12 | 4 | 5 | |
| extra | 16 | **40** | Derecha = DIN de audio |
| extra | 15 | 38 | |
| extra | 17 | **37** | Derecha = BCLK de audio |
| extra | 18 | **54** | Derecha = MCLK de audio |
| extra | 19 | **52** | Derecha = DOUT de audio |
| extra | 55 | **49** | Derecha = WS de audio |

Los pines extra de la ranura derecha son el bus del audio. Se sospechó de ellos por una voz metálica
con el Interaction puesto, pero la prueba con y sin el módulo salió bien en los dos casos.

## Módulos probados

### Cámara (izquierda)

| Dato | Valor confirmado |
|---|---|
| EEPROM | Tipo `Camera (0x07)`, id `0x0001`, nombre `CameraBoard` |
| Sensor | SC101IOT, PID `0xda4a` |
| Ranura | **Solo la izquierda**; Co avisa si está en la derecha |
| Formato | 1280×720 UYVY, 2 búferes. Se reduce a 240×320 con PPA y JPEG por hardware |
| Foto | 0,7–1,3 s, JPEG de 10–23 KB (calidad 80) |
| Pines que maneja | Flash 34, PWDN 48, RESET 53. D2 usa el pad USB Serial/JTAG (GPIO33). Datos 16, 15, 33, 4, 14, 12, 18, 13; VSYNC 55, DE 19, PCLK 17 |
| Cada foto | `new → open → start → foto → stop → close → del`, y luego `gpio_reset_pin` de 34/48/53. Así no queda ningún aviso `conflict found` y los pines no quedan forzados si se cambia de módulo |
| Sin cámara | Co dice «No hay ninguna cámara conectada en la ranura izquierda» |
| Otro módulo | Co dice «En la ranura izquierda hay otro módulo, no la cámara» y no toca sus pines |

### Interacción (derecha)

| Dato | Valor |
|---|---|
| EEPROM | Tipo `Interaction (0x16)`, id `0x0001`, nombre `InteractionBoard` (confirmado) |
| Ranuras | Las dos (según el driver, `slot = AUTO`) |
| Botones | 2, táctiles o por GPIO; elige táctil si puede (según el driver) |
| Movimiento | Sensor PIR (según el driver) |
| Luz | Sensor de luz, nivel relativo 0–100, no son lux (según el driver) |
| LED | **6 LED RGB WS2812**: color de uno, de todos o de una tira entera (según el driver) |
| Infrarrojos | Emisor NEC: dirección y comando (según el driver) |
| Pines en la derecha | Luz 46, IR 47, botón izquierdo 11, botón derecho 10, PIR 5, LED 38 |
| Uso en Cogitador | Detectado y nombrado. Co anima los 6 LED con `animar_luces` ([app_lights](../components/app_lights/README.md)): probado en el dispositivo (arcoíris de 5 y 10 s, foto con el módulo puesto) |
| Driver | `mosaico_module_interact` del BSP: `open`, `read_inputs`, `led_set/write/fill/clear`, `ir_send_nec`, `close` |

## Otros módulos oficiales (sin probar)

El BSP trae su driver y Co los nombra si aparecen, pero aún no los usa.

| Tipo en la EEPROM | Módulo | Driver del BSP |
|---|---|---|
| `Relay (0x13)` | Relés | `mosaico_module_relay` |
| `Matrix LED (0x11)` | Matriz de LED | `mosaico_module_matrix_led` |
| `Thermal Camera (0x12)` | Cámara térmica | `mosaico_module_thermal` |
| `ToF (0x10)` | Sensor de distancia | `mosaico_module_tof` |
| `Handle (0x04)` | Mando con joystick | `mosaico_module_joystick` |
| `Sensor (0x08)`, `I/O Expansion (0x09)` | Sensores, expansión de E/S | — |
