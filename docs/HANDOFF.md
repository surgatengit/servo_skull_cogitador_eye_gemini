# Cogitador M-01 GEMINI DIRECT — traspaso para retomar el desarrollo

Última actualización: **2026-11-25**, al cierre de la sesión de 1.4.0 (cámara) y 1.5.0 (galería).
`main` = **1.5.0** (etiqueta `v1.5.0`, publicada como *Release* con el `.irisfw` compilado).

Otros documentos:
- Google Search (opcional y apagado): [GOOGLE_SEARCH.md](GOOGLE_SEARCH.md);
- plan de evolución por fases: [RESEARCH.md](RESEARCH.md);
- ideas futuras: [ROADMAP.md](ROADMAP.md).
Empieza por aquí en cualquier sesión nueva. El detalle está en [DESIGN.md](DESIGN.md)
(requisitos y arquitectura) y en [INSTALL.md](INSTALL.md) (instalación, restauración, seguridad y
el historial completo de las pruebas físicas).

## 0a. En curso: BSP oficial 9221601 (rama `feat/bsp-9221601`, 2026-12-19)

El espacio de trabajo `esp-mosaico-vibe` se actualizó a `origin/main` 9c647e2 (2026-12-16): BSP
`9221601`, utils `6dd9695` (Vibe Mode 0.5.0, GSP 1.12.1). ESP-IDF sigue en `7b9cc1ac`.

Cambios en Cogitador:
- **Sin copia del BSP.** `main/idf_component.yml` usa el BSP y `mosaico_module_camera` del submódulo.
  El BSP oficial ya activa `psram_dma_direct = true` en la pantalla (`d9774e5`), el arreglo de fondo
  que teníamos pendiente; `third_party/` y `tools/check_bsp_fork.py` se han borrado.
- **Cámara:** el BSP (`6286e01`) ahora mantiene `CAM_RESET` bajo durante el pulso de PWDN en cada
  `new` y lo vuelve a bajar al cerrar. Nuestro pulso propio (`COGITADOR_CAMERA_SENSOR_RESET`) pasa a
  `n` por defecto porque dejaba GPIO53 como entrada y anulaba ese reset de cierre.
- **Dependencias que suben solas:** `esp-gsp` 1.5.1 → **1.12.1** (lo exige utils),
  `esp_codec_dev` 1.6 → **2.0.0-beta5** (lo exige el BSP; `app_audio` compila sin cambios),
  `bq27220` 0.2, `BSP_LCD_QSPI_DRIVE_CAP` 0 → 2 (valor por defecto del BSP).
- **Compilación y espacios en la ruta:** GSP 1.12.1 y `usb` generan fragmentos de enlazado en
  `build/`; ESP-IDF (`__ldgen_add_fragment_files` → `spaces2list`) parte esa ruta por el espacio de
  `1 proyectos` y ninja falla (`'C:/Users/Surgat2022/Documents/1' … missing`). Con una carpeta de
  compilación sin espacios compila limpio (0 avisos, 0x2e0b10 B, cabe en `main_app`).
  Un enlace (junction) no sirve: `idf.py` y el script de compilación resuelven la ruta real.
  **Cómo se compila ahora:** `pwsh -File tools/build_bundle.ps1` → `C:\cogitador-build\…irisfw`
  (pasa `ESP_IRIS_PYTHON`, que normalmente pone `mosaico.py`). Se instala con
  `python mosaico.py iris system-update --bundle C:\cogitador-build\servocraneo_gemini_direct-system-update.irisfw`.
  `iris system-update --project` y el script de bajo ruido **fallan** con esta rama.
  Queda un enlace `C:\cogitador` → espacio de trabajo sin uso; se quita con `cmd /c rmdir C:\cogitador`.
- **Módulos en las dos ranuras (`app_modules`):** el gestor oficial `mosaico_module_mgr` arranca al
  encender (antes lo arrancaba la cámara con la primera foto), igual que el ejemplo del BSP
  `module_slot_scan`: suscripción a eventos y lectura en vivo con `get_info`. Cada cambio sale 3 s en
  la línea de estado con las dos ranuras (`CÁMARA | INTERACCIÓN`, `VACÍA | RELÉS`) y Co tiene
  `consultar_modulos` (antes se inventaba que tenía cámara). Ficha completa en [MODULOS.md](MODULOS.md).
- **Luces del Interaction (`app_lights`):** Co tiene `animar_luces` (giro, latido, arcoíris, destello,
  fijo o apagar; seis colores; 1–30 s). Usa el driver oficial `mosaico_module_interact`: abre el
  módulo, anima en su propia tarea y lo devuelve al acabar, como la cámara. Brillo bajo, medio o
  alto. Probado en el dispositivo. Una vez la voz sonó defectuosa durante un arcoíris (0 cortes de
  reproducción); luego no se repitió. Si vuelve, comparar brillo bajo y alto (eléctrico o software).
  Co llama ahora a la función antes de hablar: antes anunció luces sin encenderlas.
- **Memoria interna a vigilar:** bloque libre más grande en reposo 63 KB → 53 KB (gestor de módulos
  al arrancar) → 47 KB (driver de luces) → 40 KB tras una sesión con luces. Sin fallos de memoria.
  Si aparecen, mover pilas de tareas (gestor, luces) a PSRAM. Solo la cámara se usa; el resto se
  nombra. Los pines extra de la ranura derecha (40, 37, 54, 52, 49) son el bus I2S del audio.
  Conectar y quitar módulos con el Cogitador apagado: una conexión en caliente dejó la Wi-Fi sin
  encontrar el punto de acceso hasta apagar y encender.

Avisos del log tras instalar (2026-12-19), clasificados:

| Aviso | Origen | Qué hacemos |
|---|---|---|
| `ADEV_CODEC: Channel mask / MCLK multiple is not set` | **Nuestro** (`app_audio`, esp_codec_dev 2.0) | Arreglado: `channel_mask=0x3`, `mclk_multiple=256` explícitos (mismos valores) |
| `Not loading component extension from untrusted source … esp_iris` | **Nuestro** (plantilla antigua) | Arreglado: `MOSAICO_ESP_IRIS_ROOT` en `CMakeLists.txt`, como la plantilla Hello World |
| `gpio: conflict found for GPIO[34/48/53]` (2.ª foto de cada arranque) | BSP `mosaico_module_camera`: configura flash/RESET/PWDN en cada `new` y no libera la reserva. Los ejemplos oficiales crean la cámara una vez y no lo ven; nosotros la creamos por foto. 48/53 son pines de la ranura que usan joystick, interact, relé, matriz LED y ToF | Arreglado en `app_camera`: tras cada foto `gpio_reset_pin` de 34/48/53, solo si hay una cámara en la ranura (con otro módulo o sin módulo no se tocan); Co distingue «sin cámara» y «otro módulo». Borrador para el BSP en [UPSTREAM_BSP_CAMERA_GPIO.md](UPSTREAM_BSP_CAMERA_GPIO.md) |
| `E gpio: GPIO isr service already installed` | Táctil (`esp_lcd_touch`) y `esp_display_present` (TE) lo instalan los dos; ambos aceptan `INVALID_STATE` | Inofensivo, de componentes oficiales |
| `present_te: TE schedule=overrun … no safe full-frame window` | GSP: una trama de 23 ms no cabe en 16,7 ms; picos tras fotos y carga de WakeNet | Informativo; también lo da el firmware Vibe Mode |
| `i2s … switched from master to slave for full-duplex`, `co5300 3Ah overwritten`, `dl::Model minimize()` | BSP / esp-sr | Esperados |
| `spi_common: GPIO 25 conflict`, `bq27220: profile mismatch`, `phy_init RF calibration` | Arranque de **Vibe Mode**, no de Cogitador | Ninguna |

Comprobaciones oficiales (`check_project.py components/artifacts/generated`): sin incidencias;
`cppcheck` necesita los hooks de pre-commit (`tools/quality/README.md`).

Pruebas en el dispositivo (hechas 2026-12-19 con 21253c90): fotos tras compilar y tras reiniciar OK,
rol OK. Pendiente: «Hola ESP» (el log muestra 3 detecciones; el propietario notó fallos) y la
repetición del máster tras llamar a herramientas a mitad de frase (problema del modelo, rama aparte).
Pruebas originales (con «autorizo»): ojo fluido y `largest=` ≥ 8 192 en `diag`;
foto, luego `iris restart` y otra foto **sin apagar**; conversación larga sin chasquidos (codec 2.0);
partida de rol corta (UI GSP 1.12.1).

## 0. Anterior: 1.7.0 (rama `feat/master-turns`, 2026-12-03)

Decidido con el propietario tras salir Gemini 4 Live (2026-12-02):
- **Modelo:** `gemini-4-live` principal y `gemini-3.1-flash-live-preview` alternativo. Mismo
  endpoint `v1beta`; sin `thinkingConfig` (nivel `MINIMAL`). En 4 Live las funciones son
  `NON_BLOCKING` por defecto: el cliente añade `"behavior":"BLOCKING"` salvo en Flash Live.
- **Voces:** solo Sami (por defecto) y Brio, gratuitas y exclusivas de Gemini 4; con el 3.1 se
  usa Charon. Una voz guardada de 1.6 (Charon, Kore…) pasa a Sami.
- **Co más ágil:** personalidad sin «solemne», `silenceDurationMs` 500 ms (servidor ≈ 800 ms).
- **Máster humano:** `modo_rol` reconecta con otra personalidad (`MASTER_PERSONA`, se pierde lo
  hablado, aceptado por el propietario) y otras funciones.
- **Turnos con cartel:** `pedir_turno` cierra el micrófono al acabar el máster (estado WAITING) y
  muestra un cartel pulsable: «escuchar» abre el micrófono para un jugador o para la mesa;
  «continuar» avisa al máster (fichas leídas, acontecimientos). Tiradas ocultas con `secreta`.
- **Fin:** `terminar_partida` exige `guardar_partida`; cartel «FIN DE LA PARTIDA», la página del
  móvil sigue abierta para descargar y al pulsar vuelve Co.
- 2026-12-04: override borrado e instalada la 1.7.0 (sana, `gemini-4-live`, Sami). Primera
  partida: voces bien, continuar y guardar bien. Fallos y cambios (sin instalar aún):
  - Distorsión al rato de hablar: Gemini 4 manda el audio a tiempo real (el 3.1 iba ~30 s por
    delante) y los huecos de la Wi-Fi vaciaban el búfer. Búfer de reproducción adaptativo
    (`app_audio`, 300–1200 ms) y `play{underruns=… prebuffer=…}` en el `diag`.
  - Micrófono abierto tras hablar el máster (olvida `pedir_turno`, segunda ronda sin parar): en
    modo rol el micrófono nunca se abre solo; sin cartel sale el genérico «Os toca».
  - Repeticiones de Sami: la charla de la mesa podía interrumpir al máster en sus pausas (micro
    abierto en PROCESSING); ahora no. Además, la persona pide no repetir tras una función, y el
    registro muestra las transcripciones (`COGITADOR_LOG_TRANSCRIPTS`, beta) e
    `model interrupted by the user's voice`.
  - Título del cartel cortado («…Y VUESTRO SECRETO»): dos líneas y cartel 18 px más alto.
- Segunda partida (instalada `2816b521`): audio, cartel tras cada intervención y fin
  correctos. Nuevo fallo de modelo: dice que cambia las fichas sin llamar a `actualizar_ficha`
  e inventa `actualizar_secreto`. Persona y error de función desconocida corregidos (ver
  INSTALL.md, prueba 15).
- Instalado (`ca183102`, commit `a2c8888`). Después, a petición del propietario, la persona
  tiene una sección APERTURA: al pulsar «Mirad vuestras fichas» abre como una película (escena
  con los sentidos, cada personaje y su motivo, qué les une, suceso detonante, qué está en
  juego) y desarrolla más cada nueva ronda o cambio de escena (4–6 frases); las fichas llevan un
  motivo personal. Probado en el PC con `gemini-4-live`: apertura de 68 s.
- Tercera partida (`fc7e178d`): apertura y fichas al cambiar de juego bien. Corregido después:
  secretos nuevos al cambiar de juego, no decir notas internas ni inglés, y el corte de la frase
  pendiente al pulsar «Continuar» ya no saca un «Os toca» de más (ver INSTALL.md, prueba 15).
- Pendiente: una partida corta para confirmar esos tres cambios; después PR a `main` y Release
  1.7.0 cuando lo pida el propietario.

## 1. Estado en una frase

Cogitador M-01 **1.5.0** funciona en el ESP-Mosaico. Es un ojo mecánico GSP que:
- conversa con **Gemini Live directamente por Wi-Fi y WebSocket seguro**, sin Windows ni servicios
  intermedios;
- se despierta con **«Hola ESP»** en local;
- se interrumpe con un toque y se cierra con otro;
- no vuelve al reposo mientras Gemini prepara la respuesta y vuelve a los 15 s de inactividad;
- desde 1.3.0 tiene margen de sobra en la memoria DMA de la pantalla;
- desde 1.4.0 hace fotos bajo demanda («¿qué ves?», herramienta `capturar_imagen`) con la cámara
  izquierda SC101IOT;
- desde 1.5.0 guarda las 10 últimas fotos en flash y las muestra en una galería (contador arriba a la
  izquierda, ‹ ›, X para volver, X mantenida 1,5 s para borrarlas todas).

Todo está validado en el hardware (pruebas 1–13 de INSTALL.md).
**Limitación conocida:** tras instalar un firmware o un reinicio por software, la cámara no da
fotogramas hasta apagar y encender con el botón (ver §5 y prueba 13). El propietario lo acepta por
ahora; queda para revisar. Google Search está implementado pero
**apagado** por la cuota del plan gratuito.

| Elemento | Valor |
|---|---|
| Repositorio | `github.com/surgatengit/cogitador_gemini` (**privado**), rama `main` = **1.5.0** (etiqueta `v1.5.0`); `v1.4.0` (cámara), `v1.3.0`, `v1.2.0` y `v1.1.0` = anteriores |
| 1.5.0 | Galería de las 10 últimas fotos (partición `photos`), borrado total con la X mantenida, reset del sensor antes de cada foto (SCCB + `CAM_RESET` GPIO53) |
| 1.4.0 | Foto bajo demanda: SC101IOT, PPA + JPEG por hardware, USB Serial/JTAG desactivado, 25 fps, arreglo oficial de PWDN `b60f5d8` |
| 1.3.0 | Memoria DMA de la pantalla: copia del BSP con `trans_queue_depth = 2` (`third_party/`), bloque DMA libre de 63 488 B estable (antes 8 192 B), aviso de reservas fallidas |
| 1.2.0 | Google Search opcional y **desactivado** (`COGITADOR_GOOGLE_SEARCH=n`, cuota del plan gratuito), espera mientras el modelo piensa, motivo de cierre en los logs |
| Ruta local | `esp-mosaico-vibe/projects/servocraneo_gemini_direct/` (repo Git propio, dentro del espacio de trabajo) |
| Firmware en el dispositivo | **v1.5.0 final** (`main`, pulso de `CAM_RESET` + reset por SCCB), instalada desde la Release con `iris system-update --bundle` (2026-11-25). Fotos correctas tras la instalación sin apagar; `iris restart` + foto aún sin probar con esta versión |
| Dispositivo | ESP-Mosaico, Device ID `4553502d4952495301001c2904d11390`, USB (COM7 control / COM6 datos) |
| Modelo Gemini | 1.7.0: `gemini-4-live` (principal) / `gemini-3.1-flash-live-preview` (alternativo); hasta 1.6.1: 3.1 / 3.8 |
| Clave de API | Provisionada en la NVS propia del dispositivo (`cog_secret`); no está en el repo |
| App anterior | ESP-Claw = Mosaico-Claw 0.8.0, Idea **100000** (restaurable desde Vibe Mode → Mis Ideas) |

### En curso: 1.6.0 RoleMaster (rama `feat/rolemaster`)

- Cuatro voces (Charon, Algenib, Kore, Sulafat):
  - herramienta `cambiar_voz`, que reconecta con la voz nueva;
  - botón de voz en el bisel;
  - `provision_key.py --voice`.
- Dados reales:
  - `tirar_dados` con RNG por hardware y panel animado de hasta 10 dados;
  - tres modos: `suma`, `porcentaje` (d100 con dos d10) y `reserva` (éxitos con `exito_con`);
  - botón de dados para que tiren los jugadores en modo rol: tira lo que prepara el máster con
    `preparar_tirada` (2d20 al empezar) y su etiqueta lo dice («2D20», «D%», «6D10»). Se envía a
    Gemini como texto; si el modelo está hablando, al terminar su respuesta.
- `modo_rol`: máster de rol en la personalidad, espera de 180 s antes de cerrar.
- `mostrar_secreto`: al móvil del jugador (página `app_rol_web` en la Wi-Fi de casa, solo en modo
  rol) o a la tarjeta de pantalla.
- Probado en el PC (tests, simulador, página con servidor simulado).
- Prueba 14 en el dispositivo (commit `1f7153b`): todo correcto salvo las tiradas del D20 hechas
  mientras Cogitador hablaba, que no llegaban a Gemini. Corregido en `06dfd94` y comprobado en el
  dispositivo.
- Modos de tirada: probados en el dispositivo (reserva y preparar porcentaje). Fallo de 2
  peticiones a la vez corregido con 8 (`c9b40e4`).
- Sala de espera, fichas en el móvil, secretos para quien entra tarde, aviso de secretos sin
  leer, cambio de móvil, guardar/cargar partida (NVS `cog_game`) y descargar/subir el archivo:
  probados en el PC (tests y página con servidor simulado); falta la prueba 14, pasos 10–17, en
  el dispositivo.

## 2. Entorno

- ESP-IDF en `C:\esp\esp-idf-master`, commit exacto `7b9cc1ac79f865983f59bb8ff3ff43eb74ff1dbe`
  (6.2.0), herramientas en `%USERPROFILE%\.espressif` (instaladas solo para `esp32s31`).
- Python 3.13, GitHub CLI autenticado como `surgatengit`.
- **La ruta del espacio de trabajo tiene espacios** (`1 proyectos`): compila siempre con
  `IDF_CONFIGDEP_ENABLE=0` (el runner y `mosaico.py` ya lo hacen en Windows).
- El simulador usa MSVC (Visual Studio) vía `cmake` del entorno de ESP-IDF: activa antes `export.ps1`.

Comandos habituales (desde la raíz `esp-mosaico-vibe`):

```powershell
$env:IDF_CONFIGDEP_ENABLE = "0"
python submodule/esp-mosaico-utils/mosaico-tools/skills/idf-low-noise-build/scripts/idf_low_noise_build.py --project projects/servocraneo_gemini_direct --idf-path C:\esp\esp-idf-master build
```
```powershell
Set-Location C:\esp\esp-idf-master; . .\export.ps1; Set-Location -
python mosaico.py project sim --project projects/servocraneo_gemini_direct --interactive
```
```powershell
python mosaico.py iris device-status --project projects/servocraneo_gemini_direct --json
python mosaico.py iris logs --snapshot --project projects/servocraneo_gemini_direct
python mosaico.py iris system-update --project projects/servocraneo_gemini_direct
```

## 3. Reglas de trabajo acordadas con el propietario

1. **Ninguna escritura en el dispositivo sin autorización expresa en el chat**: instalar, reiniciar,
   cambiar el modelo, cargar o borrar la clave. Las lecturas (`device-status`, `logs --snapshot`,
   `screenshot`) son seguras.
2. Solo `python mosaico.py` toca el dispositivo. Nunca `idf.py flash`, `esptool` en escritura,
   `recover` (salvo último recurso autorizado), borrado de flash, particiones fuera de la región de
   aplicación ni eFuses.
3. **Instalar con `iris system-update`.** `iris app-update` falla con `recovery_required` porque este PC
   no tiene registro de `recover` para el dispositivo. **No ejecutes `recover` para arreglarlo**:
   reescribiría Vibe Mode con 0.4.1 sin saber qué versión tiene el dispositivo.
4. Rama por tarea (`feat/...`), commits descriptivos con trailer `Co-Authored-By`, push al repo privado
   al final de cada etapa funcional; fusión a `main` solo cuando el propietario lo pide.
   Antes de cada push: escanear secretos (`AIza…`, tokens, `.env`, binarios, `sdkconfig`, `.gateway/`).
5. Se trabaja **solo** dentro de este proyecto: no modificar submódulos (BSP, utils), otros proyectos
   ni el repo padre.
6. Comunicación en español de España.

## 4. Mapa del código

| Componente | Qué hace | Notas clave |
|---|---|---|
| `main/main.c` | Raíz de composición | NVS ilegible → ojo violeta «ERROR DE NVS», nunca borra |
| `app_cogitador_eye` | Ojo GSP (escena `ui/main.json`), animación a 30 fps, toque | Brillo cuantizado (≤10 Hz) por la presión DMA de la pantalla |
| `app_cogitador_session` | Máquina de estados, vigilantes, diagnóstico | Logs `diag st=…` cada 5 s en conversación y 10 s en reposo |
| `app_gemini_live` | Cliente WSS + protocolo Live | TLS en PSRAM, búfer WS de 4 KB, 409 → sesión nueva |
| `app_camera` | Foto bajo demanda (1.4.0): abre la cámara, captura un fotograma, PPA a 240×320 y JPEG por hardware ≤ 24 KB, y la cierra | La cámara parchea ESP-IDF (sección 5); componente de cámara del BSP del submódulo |
| `app_photos` | Anillo de las 10 últimas fotos en la partición `photos`, para la galería (1.5.0) | Solo desde la tarea de la sesión (pila interna); cabecera escrita al final y CRC |
| `app_audio` | ES8311 a 48 kHz; 16 kHz de subida, 24 kHz de bajada | Ganancia 24 dB, volumen 70 |
| `app_wake` | WakeNet10 `wn10_es_holaesp` (esp-sr 2.6.2) | Detector solo en reposo; se devuelve si el bloque DMA < 8 KB |
| `app_wifi` | Estación con credenciales de Vibe Mode | `WIFI_STORAGE_RAM`, sin ahorro de energía |
| `app_secrets` | Clave y modelo en NVS + RPC `0x5658` | Sin RPC de lectura de la clave |
| `tools/provision_key.py` | Provisión de la clave por USB | CLI en el mismo proceso; nunca en argv ni en logs |

Kconfig (`components/app_cogitador_session/Kconfig`): `COGITADOR_GEMINI_MODEL`, `COGITADOR_GEMINI_FALLBACK_MODEL`,
`COGITADOR_WAKE_WORD`, `COGITADOR_IDLE_TIMEOUT_S`=15, `COGITADOR_PREROLL_MS`=2000, `COGITADOR_SILENT_MODEL_VOICED_FRAMES`=250,
`COGITADOR_VOICED_PEAK_THRESHOLD`=1036 (≈ −30 dBFS), `COGITADOR_MIC_GAIN_DB`=24, `COGITADOR_SPEAKER_VOLUME`=70.
Desde 1.2.0: `COGITADOR_GOOGLE_SEARCH`=**n** (el servidor cierra con 1011 los `setup` con
`googleSearch`; ver INSTALL.md, prueba 10), `COGITADOR_SHOW_SEARCH_SOURCES`=n (búsqueda discreta, sin citar
fuentes, por decisión del propietario) y `COGITADOR_RESPONSE_TIMEOUT_S`=30 (espera máxima sin salida del modelo
mientras hay una respuesta pendiente; durante ese tiempo no corre el reposo).

Pruebas en PC (MSVC) del análisis de `groundingMetadata` y del formato de la línea de estado:
`powershell -File tools/host_tests/run.ps1`.

Particiones (1.5.0): prefijo inmutable de Vibe Mode, `nvs` 0x200000, `main_app` 0x210000 (11 712 K),
`photos` 0xD80000 (512 K, fotos de la galería),
`model` 0xE00000 (1 M, `srmodels.bin`), `ui_apps` 0xF00000 (1 M). El paquete de System Update tiene
4 componentes: tabla, app, `ui_apps` y `model`.

## 5. Trampas conocidas (lee esto antes de tocar nada)

- **Memoria DMA de la pantalla (la más importante).** El BSP fija `psram_dma_direct = false` y
  transacciones SPI de 7 680 B (8 líneas) con cola de 10, así que **cada trozo de fotograma reserva un
  búfer intermedio interno DMA contiguo**. Si el bloque libre más grande baja de ~7,7 KB, el ojo se
  congela. Mitigaciones activas: TLS y Wi-Fi/LWIP en PSRAM, `SPIRAM_MALLOC_ALWAYSINTERNAL=4096`,
  `SPIRAM_MALLOC_RESERVE_INTERNAL=65536`, búferes propios en PSRAM, brillo cuantizado y la salvaguarda
  del detector. Mínimo observado: **8 192 B** (margen ajustado). Vigila `largest=` en los logs `diag`
  al añadir cualquier función. La solución de fondo sería que el BSP active `psram_dma_direct`.
  De 1.3.0 a 1.7.0 Cogitador usó una copia del BSP con `trans_queue_depth = 2`. **Desde el BSP
  `9221601` (rama `feat/bsp-9221601`)** el oficial activa `psram_dma_direct = true` (`d9774e5`) y la
  copia se retiró; sigue vigilando `largest=`.
  El `diag` avisa además de cualquier reserva de memoria fallida (`allocation failures: …`).
- **La cámara parchea ESP-IDF (decisión del propietario, 2026-11-25, fase 2).** Al configurar CMake,
  `mosaico_module_camera` aplica `patches/esp-idf-dvp-frame-capture-stability.patch` (157 líneas del
  driver DVP `esp_driver_cam`) **sobre `C:\esp\esp-idf-master`**. Además aplica un parche del sensor
  SC101IOT en `managed_components`, dentro del proyecto.
  - Se aceptó la opción 2 (dejar que parchee) porque en este PC solo se compila Cogitador.
  - El commit de ESP-IDF sigue siendo `7b9cc1ac79f8`, pero su árbol queda modificado.
  - Compruébalo con `git -C C:\esp\esp-idf-master status`. Para deshacerlo:
    `git -C C:\esp\esp-idf-master checkout components/esp_driver_cam`.
  - Otro PC necesita el mismo parche (lo aplica la propia compilación) para tener capturas estables.
  - A 2026-11-25, ESP-IDF `master` aún no incluye el arreglo. Si se actualiza ESP-IDF y ya lo trae, el
    componente lo detecta («already applied») o avisa sin romper la compilación.
- **Reinicio por software y cámara (prueba 13).**
  - Tras `iris restart` o una instalación, la cámara no entrega fotogramas hasta apagar y encender.
  - El README oficial lo explica: hay que esperar a que terminen la LCD y la PPA antes de
    `esp_restart()`.
  - Cogitador registra un manejador de apagado que pausa GSP (`esp_gsp_esp_lcd_pause`). Probado: **no
    basta**.
  - Causa más probable: el sensor no se apaga en un reinicio por software (mismo `VCC_3V3` que la
    pantalla, reloj propio, sin pin de reset) y `esp_video` nunca le manda un reset; `esp32-camera` sí
    lo hace siempre. El reset por SCCB solo no bastó tras `iris restart`.
  - El esquemático oficial V1.4 tiene `CAM_RESET` en GPIO53 (activo a nivel bajo) y el driver lo
    ignora. `app_camera` ahora da un pulso en `CAM_RESET`, después el reset por SCCB y reescribe el
    formato antes de cada foto (`COGITADOR_CAMERA_SENSOR_RESET`). Validación pendiente.
  - **BSP `6286e01`:** el componente oficial ya secuencia `CAM_RESET` y PWDN en cada apertura y cierre;
    nuestro pulso queda desactivado por defecto. Pendiente: foto tras `iris restart` sin apagar.
  - Si no basta: el reinicio del S31 no resetea los DMA (`IDF-14841`); siguiente paso, parar los
    canales AXI-DMA en el manejador de apagado, como hace el P4.
- **Componente de cámara con el arreglo oficial de PWDN `b60f5d8` (prueba 13).** Con el de nuestro
  BSP `5f88b91`, el driver genérico manejaba CAM_PWDN con una polaridad equivocada para el módulo, y
  el sensor respondía pero no entregaba fotogramas. Ya viene en el BSP del submódulo.
- **Formato del SC101IOT: solo 1280×720 a 25 fps (cámara, 1.5.0).** Con el de 15 fps la cámara
  tampoco entrega fotogramas. `sdkconfig.defaults` lo fija como formato por defecto y no compila el de
  15 fps (prueba 13).
- **USB Serial/JTAG debe seguir desactivado (cámara, 1.4.0).** `# CONFIG_USJ_ENABLE_USB_SERIAL_JTAG is not set`
  en `sdkconfig.defaults`. GPIO33/34 son D2 y el flash de la cámara: con el USJ activo, el SC101IOT
  transmite pero ningún fotograma se completa (`VIDIOC_DQBUF` agota el tiempo; prueba 12). Cogitador no usa el
  USJ: la consola va por UART y ESP-Iris por el USB-OTG HS.
- **Cambiar valores por defecto de Kconfig o de `sdkconfig*.defaults` no afecta a un `build/sdkconfig`
  existente.** Borra `build/sdkconfig` (es generado) y recompila; compara después el diff de `CONFIG_`.
- **Pilas de tareas en PSRAM: no.** La sesión lee la NVS; con la caché desactivada durante una
  operación de flash, una pila en PSRAM provoca una aserción.
- `gemini-3.8-live` estuvo mudo por WebSocket directo (pruebas 2–3) y luego respondió (prueba 7):
  es intermitente. El vigilante de modelo mudo cambia una vez por arranque tras 10 s de voz sin respuesta.
- Errores `409 Conflict` en Google AI Studio = reconexiones rápidas con *handle* de reanudación;
  ya gestionados (se descarta el *handle*).
- «Hola ESP» está apagado a propósito mientras Cogitador habla (la interrupción es por toque).
- La aplicación ocupa 2,51 MB: no cabría en `vibe_mode` (1,75 MB); ESP-IDF solo avisa y es correcto.
- Los avisos `CMake Warning … object file directory … 250 characters` y los de `component_validation`
  vienen de la ruta larga y de ESP-IDF; no son errores.

## 6. Pendiente y siguientes pasos

El plan principal está en [RESEARCH.md](RESEARCH.md) §9. Estado:
- **Fase 0 (verificaciones) hecha:** `iris` usa el USB-OTG con TinyUSB, no el USB Serial/JTAG que
  comparte pines con la cámara, y la cámara es el módulo V1.4 (SC101IOT, enfoque manual).
- **Fase 1 (memoria DMA) hecha:** 1.3.0.

Siguientes, en el orden recomendado:

1. **Fase 2, cámara bajo demanda** («Co, ¿qué ves?»): captura única, JPEG por hardware y
   `realtimeInput.video`.
2. **Fase 3, funciones propias:** emoción del ojo, sensores y mensaje «CUOTA AGOTADA» sin reintentos.
   Es independiente de la fase 2.
3. **Fase 5, interrupción por voz:** primero «Hola ESP» durante la respuesta, que ahora es viable con
   el margen de DMA; después, AEC con referencia por software.
4. **Fase 4, alimentación:** compilación de diagnóstico del BQ27220 y después la base magnética
   (ROADMAP.md §3).
5. **Fase 6, seguimiento de movimiento** para orientar el iris (rejilla 32×24, idea de jamiryo, MIT).

Otros pendientes:

- **Google Search:** reactivar solo con cuota. Comprobarlo antes con `tools/test_live_setup.py`
  (GOOGLE_SEARCH.md).
- **BSP:** hecho aguas arriba (`psram_dma_direct = true`, `d9774e5`); copia retirada en `feat/bsp-9221601`.
- Ajuste fino: latencia, umbral de voz, volumen y personalidad.
- Pruebas de larga duración: sesiones de más de 15 min con compresión, reanudación y `goAway`.
- Seguridad opcional (irreversible, **requiere autorización expresa**): cifrado NVS con HMAC en eFuse.
- Opcional: empaquetar como Idea (`mosaico.py project package`).
- Si `GEMINI_API_KEY` sigue como variable de entorno persistente en Windows, el propietario puede
  eliminarla: `[Environment]::SetEnvironmentVariable("GEMINI_API_KEY", $null, "User")`.
- Los registros del dispositivo solo conservan unos 20 s tras el arranque. Para las pruebas de voz, abre
  una captura en directo: `python mosaico.py iris logs --project projects/servocraneo_gemini_direct
  --timeout 240`.

## 7. Cómo verificar rápidamente que todo sigue bien

1. `iris device-status --json` → `firmware_mode=normal`, `project_name=servocraneo_gemini_direct`,
   `app_version=1.3.0`, `crash_count=0`.
2. `iris logs --snapshot` → `app_wake: listening for "Hola ESP"`, `search off`,
   `diag st=0 … largest=` de unos 63 488 (con 1.2.0 era 8 192–12 288; si baja de 8 192 el ojo puede
   congelarse) y ningún `Display render failed` ni `allocation failures`.
3. Prueba de voz: «Hola ESP» → ámbar → rojo; pregunta → verde con voz; un toque interrumpe; otro cierra.
4. Para pruebas de voz con medidas, usa una captura en directo (sección 6).
