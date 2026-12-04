# Cogitador M-01 — Instalación, restauración y seguridad

Estado: **v1.0 (2026-11-24)**. Verificado sobre el código del espacio de trabajo
(`esp-mosaico-utils` en `f58f4f9`, Vibe Mode empaquetado 0.4.1, ABI 2, layout 5).
**Nada de esto se ha ejecutado todavía en el dispositivo.**

Regla general: solo `python mosaico.py` toca el dispositivo. Nunca `idf.py flash`,
`esptool` en escritura, borrado completo de la flash ni cambios de particiones o eFuses.

> **Versión 1.1.0 («Hola ESP»):** cambia la tabla de la región de aplicación. `main_app` pasa a
> 12 224 K y se añade `model` (data/spiffs, 1 MiB en `0xE00000`) con `srmodels.bin` (~418 KB).
> El paquete tiene **cuatro** componentes: tabla, aplicación, `ui_apps` y `model`. Siguen intactos el
> prefijo inmutable, `nvs` (clave y override de modelo) y la NAND. Para volver a ESP-Claw
> (Mis Ideas → 100000), Vibe Mode reescribe su propia tabla, y `model` queda dentro del `main_app`
> de ESP-Claw. Requiere `system-update`; `app-update` no sirve porque cambia la tabla.

## 1. Qué escribe `iris system-update`

El paquete `.irisfw` lo genera `mosaico-tools/tools/prepare_system_update.py` y contiene
exactamente **tres componentes**:

| # | Componente | Destino | Contenido |
|---|---|---|---|
| 1 | `partition_table` | `0x8000` (4 KiB) | Tabla de Cogitador (abajo) |
| 2 | `application` | `main_app` `0x210000` | `servocraneo_gemini_direct.bin` (≈2,0 MB) |
| 3 | `data` `ui_apps` | `0xF00000` (1 MiB) | Paquete GSP del ojo (≈18 KB) |

El preparador **rechaza** por diseño cualquier imagen dirigida al prefijo inmutable o a
particiones NVS (`nvs`, `nvs_keys`). Vibe Mode vuelve a validar el manifiesto en el dispositivo
(ABI, layout, versión mínima 0.2.0, chip y tamaño de flash).

**No se escriben:** bootloader (`0x2000`), `otadata`, `phy_init`, `sysmeta`, `vibe_mode`,
`coredump`, `nvs` (`0x200000`) ni la memoria NAND.

### Tabla de particiones: base (`recover`) frente a Cogitador

| Partición | Base | Cogitador | ¿Cambia? |
|---|---|---|---|
| otadata, phy_init, sysmeta, vibe_mode, coredump | prefijo inmutable | idéntico | No (lo impone el contrato) |
| nvs `0x200000` | 64 K | 64 K | No |
| main_app `0x210000` | 14 272 K | 13 248 K | Se reduce 1 MiB |
| ui_apps `0xF00000` | — | 1 M | Nueva (último MiB del antiguo `main_app`) |

### ¿Sustituye a ESP-Claw?

- En el firmware, «ESP-Claw» solo aparece como dominio de los servicios de Ideas de Vibe Mode
  (`mosaico-vibe-rec-ver.esp-claw.com`: recomendaciones y OTA estable). Esos servicios forman
  parte de **Vibe Mode**, que `system-update` **no toca**.
- Si ESP-Claw es **la aplicación que arranca hoy** (en `main_app`), **sí la sustituye**:
  Cogitador ocupa `main_app` y la tabla pasa a la de Cogitador. La aplicación queda inactiva,
  pero su copia descargada en la NAND (`/nand/ideas/<código>/current/`) no se borra.
- La primera prueba física empieza con `iris device-status` (solo lectura) para confirmar
  qué firmware y qué versión de Vibe Mode hay realmente instalados.

## 2. Qué se conserva y qué se pierde

| Dato | Ubicación | Con `system-update` de Cogitador | Al volver a ESP-Claw desde Mis Ideas | Con `recover` |
|---|---|---|---|---|
| Vibe Mode y su versión | `vibe_mode` | Se conserva | Se conserva | Se reescribe con el paquete revisado 0.4.1 |
| Bootloader | `0x2000` | Se conserva | Se conserva | Se reescribe |
| Wi-Fi e información compartida de Vibe | `sysmeta` | Se conserva | Se conserva | No se escribe |
| Identidad del dispositivo y emparejamientos | `sysmeta` / NVS protegida | Se conserva | Se conserva | No se escribe |
| Ideas descargadas (Mis Ideas) | NAND | Se conserva | Se conserva | No se escribe |
| Datos de ESP-Claw en NVS de app | `nvs` `0x200000` | Se conservan (Cogitador usa su propio espacio de nombres `cog_secret`) | Siguen ahí | No se escribe |
| Clave de Gemini de Cogitador | `nvs` `cog_secret` | — | **Sigue ahí si no se borra antes** | No se escribe |
| Binario de ESP-Claw en NOR | `main_app` | **Se sobrescribe** | Se reinstala desde la NAND | Ver nota |
| Volcados de memoria previos | `coredump` | Se conservan; `mosaico.py` los guarda antes de escribir | — | — |

Nota: `recover` escribe `bootloader`, `partition-table`, `otadata` y `vibe_mode` desde
`firmware/recovery/`, y arranca en Vibe Mode. La aplicación se instala después.

### Estado observado antes de instalar (2026-11-24, solo lectura)

Lectura con `iris list` y `iris device-status` por USB, sin escrituras ni reinicios:

| Campo | Valor |
|---|---|
| Device ID | `4553502d4952495301001c2904d11390` (serie USB `1C2904D11390`) |
| Modo | `normal` (aplicación en `main_app`), ESP-Iris 0.2, contrato `esp-mosaico/v2`, ABI 2, layout `mosaico-retained-test-2m-v2` |
| Aplicación | **Mosaico-Claw 0.8.0** (Idea **100000**, «ESP-Claw»); SHA-256 `ce9f5d16a40ff4040306add4d78f3f83d6d8f99321389b15407e2cc570a4d323` |
| ESP-IDF de la app | `v6.1-dev-8142-g188e3e55bb2` (la misma base que Vibe Mode 0.4.1 empaquetado) |
| Salud | `crash_count 0`, sin bucle de bloqueos ni recuperación pendiente |
| Memoria | PSRAM total 26,8 MB (22,1 MB libres); RAM interna 346 KB (110 KB libres, mínimo 64 KB) |
| Datos de ESP-Claw | En la **NAND**: `/nand/router_rules`, `/nand/scheduler`, `/nand/memory`. `system-update` no los toca |
| Wi-Fi | Conectado con las credenciales de Vibe Mode (IP privada, región ES) |
| Versión de Vibe Mode | No la informa la aplicación. `system-update` exige al menos 0.2.0 y la comprueba antes de escribir; se ve en Vibe Mode → Acerca de |

Conclusión: ESP-Claw es la aplicación que arranca hoy y **será sustituida** en `main_app`.
Su código Ideas es 100000; sus datos en la NAND, el Wi-Fi y Vibe Mode se conservan.

### Instalación de Cogitador 1.0.0 (2026-11-24, autorizada)

| Evidencia | Valor |
|---|---|
| Operación | `iris system-update`, operation `17e90e9e8ac14518b4dcb5b58bf26d20`, `status: succeeded`, `validated: true`, `healthy: true` |
| Componentes escritos | Tabla `0x8000` (sha `3c26b245…`), aplicación `0x210000` (2 040 192 B, sha `b92d1c0a…`), `ui_apps` `0xF00000` (17 744 B) |
| Bootloader | Sin cambios (`46ebaa95…` antes y después) |
| Boot IDs | ESP-Claw `5011400773332120379` → Vibe Mode (escritor) `7763685529854875385` → Cogitador `14452938182979607246` |
| Estado en vivo | `normal`, `servocraneo_gemini_direct` 1.0.0, firmware sha `d82574ec…` (igual al ELF), `crash_count 0` |
| Arranque | `app_secrets` (clave ausente), GSP 480×480 en marcha, audio 48/16/24 kHz, sesión con `gemini-3.8-live`, Wi-Fi conectado en 8,4 s |
| Memoria | RAM interna libre 101 KB (mínimo 52 KB); PSRAM 29,8 MB libres de 31,6 MB |
| Pantalla | `iris screenshot`: ojo cian en reposo y parpadeos. Una captura muestra un desgarro horizontal del iris en movimiento; queda por confirmar en la pantalla física |

### Primera prueba de voz (2026-11-24)

- La clave se provisionó por RPC (`{"api_key":true}`). No aparece ninguna cadena `AIza…` en los logs
  del dispositivo, de `mosaico.py` ni del Gateway.
- **Gemini Direct funciona de extremo a extremo con `gemini-3.8-live`:** `setupComplete` en unos 300 ms,
  cuatro turnos completos ESCUCHANDO → PROCESANDO → HABLANDO → ESCUCHANDO, cierre y reapertura por toque.
- Un corte de transporte (código 0) se recuperó solo con `sessionResumption` en 3 s.
- **Fallo encontrado:** la RAM interna mínima bajó de 52 KB a **11,5 KB** con la sesión activa, y la
  pantalla perdió fotogramas (289 × `spi transmit (queue) color failed` / `TE ticket … ESP_ERR_NO_MEM`).
- **Corrección (pendiente de instalar con `iris app-update`):** TLS y búferes de Wi-Fi/LWIP en PSRAM
  (`CONFIG_MBEDTLS_EXTERNAL_MEM_ALLOC`, `CONFIG_SPIRAM_TRY_ALLOCATE_WIFI_LWIP`), búferes del WebSocket
  de 16 a 4 KB, y búferes de audio y de envío en PSRAM. La tabla de particiones no cambia.

### Pruebas 2–4 (2026-11-24): memoria, diagnóstico y modelo

| Prueba | Firmware / modelo | Resultado |
|---|---|---|
| 2 | Corrección de memoria / `gemini-3.8-live` | Pantalla arreglada: 0 errores, RAM interna mínima **40,6 KB** (antes 11,5 KB). Pero 0 turnos: Gemini no transcribe |
| 3 | + diagnóstico / `gemini-3.8-live` | Micrófono correcto (25 tramas/s, picos −3…−11 dBFS hablando, −42 dBFS en silencio); **734 tramas enviadas sin fallos**; el servidor solo devuelve 3 mensajes iniciales: **ni transcripción ni audio** |
| 4 | Igual / **`gemini-3.1-flash-live-preview`** (RPC `set_model` + `iris restart`) | **Funciona:** 6 turnos completos, 5 transcripciones, 326 fragmentos de audio, una reanudación automática tras un corte, 7 envíos fallidos de 1 880 |

Conclusiones:

- **`gemini-3.8-live` no procesa el audio por WebSocket directo** (coincide con los informes del foro de Google).
  El dispositivo usa ahora `gemini-3.1-flash-live-preview` mediante el override guardado en NVS.
  El paso automático al modelo alternativo no se activó porque 3.8 completa `setupComplete` y luego calla;
  solo se detectaban fallos de conexión.
- **El micrófono satura:** picos de 0 dBFS al hablar y por el eco del altavoz mientras Cogitador habla.
  Bajar la ganancia de 30 dB.
- Hay cortes de transporte esporádicos (código 0) que se recuperan con `sessionResumption`.

### Prueba 5 (2026-11-24): versión con 3.1 por defecto, 24 dB y vigilante

- Instalación por `system-update`: validada, sana, firmware `d5c4c7b3…`; la clave y el override se conservan.
- **4 turnos completos** con `gemini-3.1-flash-live-preview`, 0 errores de pantalla, sin bloqueos.
- Micrófono a 24 dB: voz con picos de unos **−12 dBFS** (antes −3/0 dBFS). Los 0 dBFS restantes son
  eco del altavoz mientras Cogitador habla, con el micrófono silenciado (no se envía).
- 2 × `websocket_client: Could not lock ws-client within 20 timeout`: el `audioStreamEnd` coincide con la
  llegada del audio del modelo y se descarta. Inofensivo; pendiente de mejora menor.

### Prueba 6 (2026-11-24): versión 1.1.0 con «Hola ESP»

- System Update con **cuatro componentes**, aceptado por Vibe Mode
  (`data image and readback verified: label=model`). El modelo se carga (`Successfully load srmodels`)
  y escucha con 512 muestras por trama a 16 kHz.
- **2 activaciones por voz** correctas; sesión lista en ~0,6 s; pre-roll de 560–600 ms; 6 turnos.
  El regreso al reposo a los 30 s funcionó; el cierre por toque quedó registrado
  (`tap in state 2`) y la escucha local se rearmó.
- **Fallo:** 29 fotogramas fallidos (`spi transmit (queue) color failed`, `ESP_ERR_NO_MEM`) solo
  entre los 149 y 161 s, con el detector recreado justo tras cerrar la primera sesión.
  Causa: el BSP fija `psram_dma_direct = false` y transacciones de 7 680 B (8 líneas) con cola de 10,
  así que cada trozo pide un búfer intermedio de RAM interna DMA (`spicommon_dma_setup_priv_buffer`).
  Con la RAM troceada tras la sesión no hay bloques contiguos.
- **Mitigación en la app (pendiente de instalar):** brillo cuantizado (8 niveles, ≤10 Hz), espera
  de 1,5 s antes de crear el detector y diagnóstico del bloque interno DMA contiguo más grande.
  **Recomendación aguas arriba:** que los responsables del BSP evalúen `psram_dma_direct = true`
  para el CO5300 (elimina los búferes intermedios a cambio de algo de velocidad).

### Prueba 7 (2026-11-24): 15 s, brillo cuantizado y diagnóstico de memoria

| Momento | RAM DMA interna libre | Bloque contiguo mayor | Pantalla |
|---|---|---|---|
| Arranque, reposo con detector | 39 KB | 8 192 B | bien (al límite) |
| Conversación (detector destruido) | 27,5 KB | 8–12 KB | bien |
| Reposo tras una sesión, detector recreado | 40 KB | **5 888 B** | **congelada** (49 fallos) |

- Cada transacción del panel (7 680 B) necesita un bloque interno DMA contiguo; el detector
  recreado tras la sesión lo impide. El usuario lo vio así: «al parar con dos toques se queda la
  animación bloqueada».
- La vuelta a reposo a los 15 s funcionó. **El vigilante de modelo mudo saltó en falso** (100 tramas,
  4 s de voz antes de la primera transcripción) y cambió a `gemini-3.8-live`, que **sí respondió**
  esta vez (también se ve en el panel de Google AI Studio).
- Errores de la API en Google AI Studio: todos `409 Conflict`, coincidiendo con reconexiones rápidas
  con *handle* de reanudación mientras el servidor aún mantenía la sesión anterior.

Correcciones (pendientes de instalar): `SPIRAM_MALLOC_ALWAYSINTERNAL` 16 → 4 KB y
`SPIRAM_MALLOC_RESERVE_INTERNAL` 32 → 64 KB; el detector se devuelve y reintenta cada 3 s si deja el
bloque DMA mayor por debajo de 8 KB; vigilante a 250 tramas (10 s); ante un 409 se descarta el *handle*
y el siguiente intento abre una sesión nueva.

### Prueba 8 (2026-11-24): reserva DMA de 64 KB y malloc > 4 KB en PSRAM

- **0 errores de pantalla** en 4 activaciones por «Hola ESP», cierres con toques y vueltas a reposo.
- Bloque DMA interno contiguo mayor: **12 800 B** en reposo con detector (antes 8 192 → 5 888 B tras una
  sesión) y 11–12 KB en conversación. La salvaguarda del detector no llegó a activarse.
- Vuelta a reposo a los 15 s correcta; ningún falso cambio de modelo con el umbral de 250 tramas.
- Carrera detectada en los registros de toques: tras interrumpir, el estado volvía a HABLANDO en ~10 ms
  (un fragmento de audio que estaba esperando hueco en el búfer de reproducción) y hacía falta un
  segundo toque. Corregido después: si el turno se interrumpió mientras ese fragmento esperaba, se vacía
  el búfer y no se anuncia un turno nuevo.

### Prueba 9 (2026-11-24): interrupción con un solo toque

- Dos interrupciones con **un toque** (`tap in state 4` → `4 -> 2`, sin volver a HABLANDO) y un
  cierre con el segundo toque. Activación por «Hola ESP» correcta.
- 0 errores de pantalla. El bloque DMA interno contiguo mínimo observado fue de 8 192 B (por encima
  de los 7 680 B por transacción; margen ajustado, vigilado por el diagnóstico).
- **«Hola ESP» (1.1.0) queda validado en el hardware.** Etiqueta Git `v1.1.0` (versión estable).

### Prueba 10: 1.2.0 con Google Search

Rama `feat/google-search`; diseño en [GOOGLE_SEARCH.md](GOOGLE_SEARCH.md). Instalación con
`iris system-update`, como siempre. No cambian ni las particiones ni la clave.

**Instalación (2026-11-25, autorizada por el propietario):**

- Antes: `app_version=1.1.0`, firmware `386d32ec304e…`, `crash_count=0`.
- `iris system-update` (commit `5495f7e`) correcto en 37 s. El paquete escribió la tabla de
  particiones, la app (2 512 688 B), `ui_apps` y `model`.
- Después:
  - mismo Device ID, `firmware_mode=normal`, `app_version=1.2.0`;
  - Boot ID nuevo, `15367548457134334378`;
  - firmware `84d60693d603…`, `crash_count=0`.
- Logs de arranque:
  - `Cogitador M-01 ready (model gemini-3.1-flash-live-preview, fallback gemini-3.8-live, search on)`;
  - `app_wake: listening for "Hola ESP"`;
  - en reposo, `diag st=0 … largest=12288`, igual que en 1.1.0.

**Primera prueba de voz:** el propietario notó al Cogitador **muy lento**. Los logs de esa conversación se
perdieron (`log_dropped_bytes`: el búfer del dispositivo no los retuvo) y una captura en directo
posterior no registró ninguna conversación de 1.2.0, así que no hay medida de latencia.
Causa probable: la frase añadida a la personalidad («busca ante hechos actuales y cita la fuente»)
empujaba a buscar y a alargar las respuestas.

**Búsqueda discreta (2026-11-25, autorizada; commit `10a6eaf`):**

- Cambios: Cogitador responde de inmediato, busca solo si se le pide o ante un dato reciente que desconoce,
  y no cita fuentes ni muestra nada en pantalla (`COGITADOR_SHOW_SEARCH_SOURCES=n`).
- `iris system-update` correcto en 42 s.
- Después:
  - mismo Device ID, `firmware_mode=normal`, `app_version=1.2.0`;
  - Boot ID `6174699672841644746`, firmware `66658c0065a5…`, `crash_count=0`.
- Logs de arranque: `search on`, «Hola ESP» escuchando y `largest=12288` en reposo.

**Prueba de voz (2026-11-25): FALLA. Cogitador no llega a conectar.** Captura en directo:

- Cada `setup` con `tools:[{"googleSearch":{}}]` recibe `closed (close code 1011)` unos 150 ms
  después.
- Pasa con `gemini-3.1-flash-live-preview` (2 intentos) y con `gemini-3.8-live` (3 intentos).
  Después aparece `Gemini Live unavailable (code 1011)` y el ojo violeta «ERROR DE CONEXIÓN».
- Sin `tools`, el mismo `setup` funcionaba en 1.1.0.
- El cliente no registraba el motivo de cierre.
- La primera prueba «lenta» fue con toda seguridad este mismo fallo: nunca hubo una sesión 1.2.0
  con búsqueda.

**Causa (2026-11-25, `tools/test_live_setup.py` ejecutado por el propietario):** el servidor
responde que se ha **excedido la cuota** con los dos modelos. El propietario usa el **plan
gratuito**.

**Decisión del propietario:** la búsqueda queda **opcional y desactivada por defecto**
(`COGITADOR_GOOGLE_SEARCH=n`). Para activarla hay que recompilar con `COGITADOR_GOOGLE_SEARCH=y` y tener cuota
disponible.

**Corrección:**

- `COGITADOR_GOOGLE_SEARCH` desactivado por defecto: Cogitador conecta como en 1.1.0 y conserva el resto de 1.2.0.
- El cliente registra ahora `server close reason: …` en las tramas de cierre.
- `tools/test_live_setup.py`: el propietario lo ejecuta en el PC con su clave para ver qué
  variante del `setup` acepta Google y con qué motivo rechaza las demás.

**Instalación sin búsqueda (2026-11-25, autorizada; commit `dae739e`):**

- `iris system-update` correcto en 49 s.
- Después:
  - mismo Device ID, `app_version=1.2.0`;
  - Boot ID `5146913244462897174`, firmware `42ff0083c79c…`, `crash_count=0`.
- Logs de arranque: `search off`, «Hola ESP» escuchando y `largest=12288` en reposo.
- Prueba de voz (2026-11-25): **Cogitador habla y funciona perfectamente**, según el propietario.
  **1.2.0 con la búsqueda desactivada queda validada en el hardware.**

Pendiente de la búsqueda discreta, si se activa con cuota disponible:

- una pregunta sencilla, que debe responder al instante;
- «¿Cuál es la última película de Nolan?»;
- «Busca…»;
- el toque para interrumpir y el reposo a los 15 s.

1. Arranque: `device-status` con `app_version=1.2.0` y `crash_count=0`. En los logs aparece
   `Cogitador M-01 ready (… search on)` y `diag st=0 … largest=` ≥ 8192.
2. «Hola ESP» → `connected; setup sent (model gemini-3.1-flash-live-preview, google search)` →
   `session ready`. **Si no llega `session ready`, el servidor rechaza el campo `tools`**: se anota y
   se recompila con `COGITADOR_GOOGLE_SEARCH=n`.
3. Pregunta sin búsqueda («¿Cuánto es siete por ocho?»). Debe comportarse como en 1.1.0, sin línea
   de fuentes.
4. Pregunta con búsqueda («¿Qué tiempo hará mañana en Madrid?»):
   - ámbar mientras busca y verde con voz, que menciona la fuente;
   - en la línea de estado, «GOOGLE: …» y después «FUENTE 1/N: …», rotando cada 3 s;
   - logs: `grounded answer: …`, `search{q=… grounded=…}` y `turn usage: … tool=…`.
5. Pregunta larga con búsqueda: no debe volver al reposo mientras busca (`pending=1` en `diag`).
   Tras terminar de hablar, a los 15 s vuelve al cian.
6. Toque mientras habla una respuesta con búsqueda: se interrumpe y vuelve a rojo, como en la
   prueba 9. Otro toque cierra.
7. Memoria: `largest=` ≥ 8192 durante las respuestas con búsqueda y ningún `Display render failed`.
8. Modelo alternativo (opcional): repetir el punto 4 con `gemini-3.8-live`.

### Prueba 11 (pendiente de autorización): 1.3.0, memoria DMA de la pantalla

Rama `feat/display-dma` (RESEARCH.md, fase 1). Cambios:
- copia del BSP con `trans_queue_depth = 2`;
- aviso de reservas fallidas en el `diag`.

Ni la funcionalidad ni las particiones cambian.

1. Arranque: `app_version=1.3.0`, `crash_count=0`, ojo cian animado y sin `Display render failed`.
2. `largest=` en reposo y tras dos o tres conversaciones (con «Hola ESP», interrupciones y cierre).
   Comparar con 1.2.0: 12 288 B en reposo y 8 192 B tras conversar. **Se espera un valor mayor.**
3. Animación del ojo fluida, sin tirones ni desgarros (antes con cola de 10 y ahora con 2).
4. Ningún `allocation failures` en los logs.

**Resultado (2026-11-25, instalación autorizada):**

- `iris system-update` correcto en 44 s.
- Estado: `app_version=1.3.0`, Boot ID `4574309094169058797`, firmware `0bd69a50b737…`,
  `crash_count=0`.
- Captura de logs en directo de dos conversaciones: «Hola ESP», preguntas, interrupción con un toque,
  cierre con un toque y vuelta al reposo a los 15 s.

| Medida | 1.2.0 | **1.3.0** |
|---|---|---|
| `largest=` en reposo | 12 288 B | **63 488 B** |
| `largest=` durante y después de conversar | 8 192 B (mínimo) | **63 488 B (constante)** |
| `int_dma_free` en reposo | 43 007 B | **108 867 B** |
| `int_dma_free` mínimo hablando | — | **91 631 B** |
| `free_internal` (device-status) | 74 975 B | **140 839 B** |

Sin `allocation failures`, sin errores de pantalla y `tx fail=0`. «Hola ESP», toque, interrupción y
reposo de 15 s funcionan igual. **El bloque DMA libre es 5 veces mayor y estable**: ya hay margen para
la cámara, el AEC o «Hola ESP» durante la respuesta.

### Prueba 12 (pendiente de autorización): 1.4.0, foto bajo demanda

Rama `feat/camera` (RESEARCH.md, fase 2). Requisito previo opcional: ejecutar
`python tools/test_live_setup.py` y comprobar que «functionDeclarations capturar_imagen» sale
**ACEPTADO** con los dos modelos.

1. Arranque: `app_version=1.4.0`, `crash_count=0` y `largest=` en reposo de unos 63 488 B.
2. «Hola ESP» → `connected; setup sent` → `session ready`. El servidor acepta la declaración de la
   función.
3. «Co, ¿qué ves?» o «Mira lo que tengo en la mano»:
   - el ojo parpadea, muestra «OBSERVANDO» y se enciende el LED rojo de la cámara;
   - Cogitador describe la escena.
   - Logs: `toolCall capturar_imagen` → `app_camera: still 240x320 JPEG … B (q…) in … ms` →
     `image … B … sent` → `toolResponse capturar_imagen sent`.
4. **Orientación y color:** pregunta por un objeto de color conocido y si la imagen está derecha. Si sale
   girada o en espejo, cambia `COGITADOR_CAMERA_ROTATION` / `MIRROR_*`. Si los colores salen cambiados
   (rojo↔azul), anotarlo.
5. Memoria: `largest=` durante y después de la foto, y ningún `allocation failures`.
6. Después de la foto, comprobar que `iris logs` y `iris device-status` siguen funcionando por USB.
7. Repetir la foto 3 veces seguidas y comprobar que no hay fugas: `int_dma_free` debe volver al mismo
   valor en reposo.

**Primer intento (2026-11-25, instalación autorizada, firmware `30b15ccc1351…`):**

- Funciona:
  - Google acepta la función: `toolCall capturar_imagen`, 3 veces.
  - El módulo se identifica como **SC101IOT** (`PID=0xda4a`, leído del propio sensor por SCCB).
  - La cámara se abre a 1280×720, se libera bien y Gemini recibe el error.
  - Sin fugas (`int_dma_free` 83 379 estable) y `largest=` de 63 488 mientras habla.
- **Falla:** `VIDIOC_DQBUF … timed out`, ningún fotograma en 1 s.
- El propietario confirma que la cámara funciona perfectamente en Vibe Mode, así que el hardware está
  bien.
- El LED rojo está encendido en reposo y se apaga al liberar la cámara, que queda en power-down.

**Hipótesis:** contención del ancho de banda de la PSRAM. Cogitador ejecutaba el código desde PSRAM
(`SPIRAM_XIP_FROM_PSRAM=y`), mientras que los ejemplos del BSP con cámara y Wi-Fi (`wifi_http_cam`,
`camera_lcd_preview`) lo desactivan.

**Compilación de diagnóstico (commit siguiente):**

- Código desde flash.
- Tiempo de espera del fotograma de 2 s.
- Una foto de prueba 8 s después del arranque, sin conversación (`COGITADOR_CAMERA_BOOT_TEST`): solo se
  registra y no se envía.
- Coste: unos 19 KB más de RAM interna, porque los búferes de ESP-Iris dejan la PSRAM.

**Diagnóstico 1 (firmware `bc4aab0b28d9…`):** con el código desde flash, la foto de prueba del
arranque, sin conversación, **también falla** (`VIDIOC_DQBUF` tras 2 s). No es contención de PSRAM, así
que se revierte. Tampoco hay conflicto de pines con el BSP ni con Cogitador.

**Diagnóstico 2 (commit siguiente):** el resolvedor eligió `esp_video` 2.6.0 / `esp_cam_sensor` 2.7.0,
mientras que openai-live-esp32 usa `esp_video` 2.5.0 con este mismo BSP.

- Se fija `esp_video==2.5.0` (trae `esp_cam_sensor` 2.6.0).
- El formato por defecto del SC101IOT pasa a 1280×720 a 25 fps, el que activa el BSP.
- La prueba del arranque intenta A (1280×720 explícito, que resulta en 15 fps) y, si falla, B (formato
  por defecto, 25 fps).

**Diagnóstico 2 (firmware `7e7d15594342…`):** con `esp_video` 2.5.0 fallan **los dos formatos**
(A, 15 fps, y B, 25 fps), también en reposo. No es la versión ni el formato.

**Diagnóstico 3 (commit siguiente):**

- Tras STREAMON se cuentan los cambios de nivel en PCLK, VSYNC, DE y D0: ¿envía el sensor?
- Prueba C: igual que A, pero con el micrófono y WakeNet parados.

**Diagnóstico 3 (firmware de `29ba3ca`):**

- La prueba C, con el audio parado, también falla.
- La sonda se ejecutó, pero el canal de registros perdió sus líneas: aparecen líneas en blanco justo
  tras «Camera stream started».
- Comprobado: ESP-Iris usa el USB-OTG HS (`TINYUSB_PORT_HIGH_SPEED_0`), así que no comparte
  GPIO33/34 con la cámara.

**Diagnóstico 4 (commit siguiente):**

- `CONFIG_USJ_ENABLE_USB_SERIAL_JTAG` desactivado. Lo hacen los ejemplos con cámara y Wi-Fi y
  openai-live-esp32, porque GPIO33/34 son D2 y el flash de la cámara; Cogitador no usa el USJ.
- Las medidas de la sonda se escriben después de cerrar la cámara, con pausas.

**Diagnóstico 4 (firmware de `9263419`): RESUELTO.**

- Con el **USB Serial/JTAG desactivado**, la foto del arranque sale bien: `still 240x320 JPEG 10107 B
  (q80) in 1911 ms`.
- La sonda mide unos 241 000 flancos en PCLK, unos 35 en VSYNC (≈ 25 fps) y actividad en DE y D0: el
  sensor siempre transmitió.
- **Causa:** el periférico USJ, activo aunque Cogitador no lo usaba, tiene los pads GPIO33/34, que son D2 y
  el flash de la cámara. Con él activo ningún fotograma llegaba a completarse.

**Prueba de voz (2026-11-25):** 3 fotos en una conversación.

- Cada una: `toolCall capturar_imagen` → `still 240x320 JPEG 13–14 KB (q80) in ~1370 ms` →
  `image … sent` → `toolResponse … sent`.
- Cogitador describe la escena.
- Según el propietario, **la orientación y los colores son correctos** (270° con espejo vertical,
  RGB565).
- `largest=` entre 47 104 y 63 488 B, sin `allocation failures` ni errores de pantalla.

**Prueba 12 superada.** Se retira el código de diagnóstico; `COGITADOR_CAMERA_BOOT_TEST` queda disponible pero
apagado.

### Prueba 13 (pendiente de autorización): 1.5.0, galería de fotos

Rama `feat/gallery`. Contiene la 1.4.0 (cámara) más:
- la partición `photos` y el componente `app_photos`;
- el contador de fotos en el bisel;
- la galería.

Diseño confirmado por el propietario el 2026-11-25 (maqueta en el simulador).

**Cambia la tabla de particiones:** `main_app` pasa de 12 224 K a 11 712 K y aparece `photos`, de 512 K. La
escribe `iris system-update`, como en 1.1.0.

1. Arranque: `app_version=1.5.0`, `crash_count=0` y `app_photos: 0 stored still(s) of 10`. El contador
   no se ve.
2. «Co, ¿qué ves?»: la foto llega a Gemini como en la 1.4.0. Después aparece
   `app_photos: still saved in slot 0`, y en el bisel, arriba a la izquierda, el contador «1».
3. Tocar el contador: galería con la foto real, «1 / 1», X, ‹ y ›.
4. Hacer 2 o 3 fotos más: ‹ y › recorren todas y la posición cambia («2 / 3»…).
5. X vuelve al ojo; a los 30 s sin tocar, la galería se cierra sola; «Hola ESP» la cierra y abre la
   conversación.
6. Mientras Cogitador habla, tocar el contador no abre la galería.
7. Reiniciar el dispositivo: el contador mantiene el número de fotos.
8. Memoria: `largest=` con la galería abierta y ningún `allocation failures`.

**Primer intento (2026-11-25, instalación autorizada, firmware `fb446eb87dbc…`):**

- La instalación, la tabla de particiones nueva (`app_photos: 0 stored still(s) of 10`) y la memoria
  están bien.
- **Las fotos vuelven a fallar** (`VIDIOC_DQBUF` timeout) y Gemini dice que «sus sistemas de visión
  fallan».

**Causa:** al retirar el diagnóstico (`a4f71d9`), el formato por defecto del SC101IOT volvió a 15 fps.

- Al pedir 1280×720, el driver toma el formato por defecto si coincide.
- En el diagnóstico 4 era el de 25 fps: la sonda contó unos 35 flancos de VSYNC en 0,7 s, es decir,
  unos 25 fps.
- **Hacen falta las dos cosas:** USB Serial/JTAG desactivado **y** el formato de 25 fps, que es el
  que activa `mosaico_module_camera`.

**Corrección:** el 25 fps pasa a ser el formato por defecto y el de 15 fps deja de compilarse
(`sdkconfig.defaults`), así el driver no puede elegirlo.

**Segundo intento (firmware `dfcef2f499fc…`, con 25 fps):** sigue fallando (`VIDIOC_DQBUF`). Ni el
formato de 25 fps ni el USB Serial/JTAG apagado bastan por sí solos.

Lo único que tenía el diagnóstico 4 y ya no está:

- la sonda, que mantenía ocupada la tarea de la sesión (núcleo 0, prioridad 8) durante unos 0,7 s
  entre STREAMON y la primera lectura;
- la foto de prueba del arranque.

**Diagnóstico 5 (commit siguiente):** cada foto se intenta así.

1. Esperar 700 ms tras STREAMON, sin ocupar la CPU.
2. Si falla, repetir con la animación del ojo pausada, sin tráfico DMA de la pantalla.
3. Si vuelve a fallar, repetir con espera activa de 700 ms, igual que hacía la sonda.

Además, la foto de prueba del arranque vuelve a estar activada.

**Diagnóstico 5 (firmware de `4a1b2f4`): fallan la foto del arranque y los tres intentos.**

Al leer el código salió que la premisa era falsa:

- `mosaico_camera_start_stream()` ya lee fotogramas por sí misma: justo después de STREAMON llama
  a `discard_stream_frames(buffer_count)`.
- El tiempo agotado se produce **dentro** de esa función. Por eso el error aparece siempre 2000 ms
  después de «Camera stream started».
- Ni la espera, ni la pausa del ojo, ni la sonda del diagnóstico 4 llegaban a actuar antes de la
  primera lectura.
- La configuración completa de `sdkconfig` del diagnóstico 4 y la actual son iguales, salvo el
  formato de 15 fps.

**Causa documentada en el repositorio oficial del BSP:**

- El commit **`b60f5d8`** de esp-mosaico/esp-mosaico-bsp (2026-10-19, «fix: update camera app»),
  posterior a nuestro `5f88b91`, hace que el módulo controle él mismo CAM_PWDN (GPIO48), con 0 normal
  y 1 dormido, «including SC101IOT».
- Hasta entonces se pasaba ese pin al driver genérico del sensor, que usa su propia polaridad.
- Encaja con lo observado: el LED rojo siguiendo el nivel equivocado, y un sensor que responde por
  SCCB pero no completa fotogramas.

**Corrección (commit siguiente):**

- `third_party/mosaico_module_camera/mosaico_camera.c` y su README pasan a la versión oficial
  `b60f5d8`, sin modificar.
- Se retira el diagnóstico 5.
- Se mantienen los 25 fps y el USB Serial/JTAG desactivado, igual que los ejemplos oficiales.

**Con el arreglo oficial `b60f5d8` (2026-11-25, firmware `e99925eb830e…`):**

- **Justo tras la instalación** (reinicio por software hecho por Vibe Mode): las fotos siguen fallando
  (`VIDIOC_DQBUF`).
- **Tras apagar y encender** (arranque en frío): **4 fotos seguidas correctas**.
  - Cada una: `still 240x320 JPEG 12–16 KB (q80)` en unos 0,7 s, enviada a Gemini y guardada
    (`still saved in slot 0…3; 4 stored`).
  - Sin errores; `largest=` entre 55 296 y 63 488 B.
- Interpretación (por confirmar):
  - El firmware anterior, con la polaridad de PWDN equivocada, dejó el sensor en mal estado.
  - El reinicio por software no corta la alimentación del módulo, así que solo el arranque en frío lo
    limpió.
  - El README del componente avisa de que un reinicio por software puede dejar la cámara en mal estado.
- **Galería:** el propietario confirma que funciona en el dispositivo (contador, fotos reales, ‹ › y X).
- **Reinicio por software (`iris restart`, autorizado, `reset_reason=3`):**
  - las 4 fotos se conservan (`4 stored still(s) of 10`);
  - **pero la cámara vuelve a fallar** (`DQBUF` timeout).
  - Tras apagar y encender, 4 fotos más correctas, guardadas en los huecos 4–7 (`8 stored`).
  - **Corrección de una conclusión anterior:** se leyó por error el arranque en frío posterior. En
    realidad, **cualquier reinicio por software deja la cámara sin fotogramas hasta apagar y encender**.
- **Causa según el README oficial del componente:** el reinicio por software puede dejar activo el DMA
  de la cámara **o de la pantalla**. Antes de `esp_restart()`, la aplicación debe esperar a que
  terminen la PPA y la LCD. Cogitador no paraba la pantalla, y los reinicios los lanza ESP-Iris
  (`iris restart` y System Update).
- **Corrección (commit siguiente):** se registra un manejador de apagado
  (`esp_register_shutdown_handler`) que llama a `esp_gsp_esp_lcd_pause()`. Esa función detiene el
  renderizado y espera a que terminen las transferencias de la pantalla antes del reinicio.
- **Resultado (firmware `f9b92c95…`):** tras arranque en frío y luego `iris restart`, la foto vuelve a
  fallar (`DQBUF` timeout). **La pausa de la pantalla no lo arregla**; se mantiene porque es inocua y
  la pide el README.
- **Hechos comprobados después:**
  - El driver de ESP-IDF resetea el controlador DVP al iniciarlo (`cam_ll_reset_register`), así que
    el lado del SoC arranca limpio.
  - La placa de cámara tiene su propio reloj (XCLK sin GPIO) y se alimenta de `VCC_3V3`, que también
    alimenta la pantalla: un reinicio por software **no apaga el sensor**.
  - El SC101IOT no tiene pin de reset (`reset_pin = -1` en el driver).
  - El driver clásico `esp32-camera` hace **siempre** un reset por software del sensor al detectarlo
    (`Doing SW reset of sensor` en `esp_camera.c`). `esp_video`/`esp_cam_sensor` tienen la orden
    (`ESP_CAM_SENSOR_IOC_SW_RESET`, registro 0x3103 bit 0) pero **nadie la llama**.
- **Corrección (commit siguiente):** `app_camera` hace ese reset antes de cada foto y vuelve a escribir
  el formato (Kconfig `COGITADOR_CAMERA_SENSOR_RESET`, activado). Sin tocar código de Espressif.
- **Resultado del reset por software (firmware `be522037…`):**
  - Tras la instalación, 2 fotos correctas sin apagar.
  - Tras `iris restart`, fallo (`DQBUF`), **también sin ninguna foto antes del reinicio** (captura en
    directo: el reset se ejecuta y el formato se reescribe, pero no llegan fotogramas).
  - Conclusión: el reset por SCCB no basta.
- **Más hechos:**
  - ESP-IDF, `esp_system/port/soc/esp32s31/system_internal.c`: el reinicio por software del S31 no para
    ni resetea los DMA (`TODO: [ESP32S31] IDF-14841`); el del P4 sí. Cámara, pantalla y SPI comparten
    el DMA AXI (3 canales).
  - Esquemático oficial `SCH_ESP_Mosaico_SC101IOT_CameraBoard_V1_4A`:
    - `CAM_RESET` = GPIO53 → pin 19 del sensor, pull-up de 10 kΩ, «0: Reset, 1: Normal»;
    - `CAM_PWDN` = GPIO48 → solo el PWDN del sensor y el LED rojo (Q3); no corta la alimentación;
    - el LDO de 2,8 V (CE a VIN) y el oscilador de 20 MHz están siempre encendidos con `VCC_3V3`.
  - El driver del SC101IOT ignora el pin de reset (`reset_pin = -1`) y nadie lo mueve.
- **Corrección (commit siguiente):** antes de cada foto, pulso de 10 ms a nivel bajo en `CAM_RESET`
  (reset por hardware), espera de 20 ms, reset por SCCB y reescritura del formato.
- **Resultado (v1.5.0 final, instalada desde la Release con `iris system-update --bundle`):**
  - la orden de la Guía A del README funciona;
  - tras la instalación, sin apagar, 2 fotos correctas (`sensor hardware + soft reset`, JPEG de
    20,9 y 21,3 KB, 0,8–1,3 s, `2 stored`); el propietario lo confirma en el dispositivo.
  - Ojo: con el reset solo por SCCB, tras la instalación también funcionó; el caso que fallaba era
    `iris restart`. **Sin probar todavía:** `iris restart` y foto con el pulso de `CAM_RESET`.
- Mientras tanto, la regla práctica aceptada por el propietario: tras cargar un firmware, si la foto
  falla, apagar y encender con el botón.

**Borrar todas (petición del propietario, commit siguiente):** mantener pulsada la X de la galería
1,5 s. La sesión borra la partición entera (no solo las cabeceras), cierra la galería, oculta el contador
y muestra «BORRANDO...» y después «FOTOS BORRADAS» durante 3 s.

**Galería y almacenamiento: superados.** Reinicio por software: pendiente de la corrección.

### Prueba 14 (pendiente de autorización): 1.6.0 RoleMaster

Comprobado en el PC:
- tests de voces, dados (rango y reparto en 200 000 tiradas), textos de tirada, tarjeta de secreto y
  tabla de jugadores;
- simulador: botones de voz y de dados, dados con crítico y pifia, tirada porcentual, reservas de
  6d10 y 10d10 (dos filas), tarjeta «SOLO PARA ÍÑIGO»;
- página del móvil con un servidor simulado: alta, secreto que llega borroso y se lee manteniendo
  pulsado.

En el dispositivo, por orden:
1. **Voz por botón:** con el ojo en reposo, toca el círculo de arriba a la derecha. Cambia la letra
   (C, A, K, S) y la línea de estado dice la voz («KORE · CHICA FIRME»). Di «Hola ESP»: habla con
   esa voz.
2. **Voz por voz:** «Ponte una voz de chico grave». Cogitador se despide, se reconecta (ámbar) y vuelve a
   escuchar con Algenib.
3. **Dados:** «Tira dos dados de veinte». Salen animados en pantalla y Cogitador dice el resultado.
4. **Modo rol:** «Vamos a jugar una partida de rol».
   - Aparece «2D20» a la derecha y «MÓVIL: 192.168.x.x» abajo.
   - Abre esa dirección en el móvil, en la misma Wi-Fi, y escribe tu nombre.
5. **Secreto:** cuando el máster reparta secretos, el tuyo llega al móvil (vibra; mantén pulsado
   para leerlo). El de un jugador sin móvil sale en la pantalla hasta tocarla.
6. **Tirada del jugador:** toca «2D20», también mientras el máster habla. Salen tus 2d20 y el
   máster los usa: si estaba hablando, la tirada le llega en cuanto termina su frase.
7. Deja de hablar 2–3 minutos en modo rol: no debe cerrarse antes de unos 180 s.
8. En modo rol, un toque mientras escucha no cierra (pone «MANTÉN PARA SALIR»). Mantén el dedo
   1,5 s sobre el ojo: sale de la partida.
9. **Tipos de tirada** (en una partida):
   - «Quiero tirar con mi habilidad de 6 en reserva de d10»: el botón pasa a «6D10». Al tocarlo
     salen 6 dados; los de 8 o más en dorado, los 1 en rojo, y abajo «N ÉXITOS».
   - «Ahora jugamos con porcentaje, tira tú»: el máster tira d100 y salen dos dados, decenas
     («40») y unidades («7»), con «RESULTADO 47».
   - Con 6 a 10 dados salen en dos filas.
10. **Sala de espera:** al empezar, el máster os da la dirección y espera. Cada vez que alguien
    entra desde el móvil, el máster le da la bienvenida. Empieza cuando le decís que estáis.
11. **Entrar tarde:** deja a un jugador sin entrar. Cuando el máster reparta los secretos, el
    suyo le espera; al entrar con su nombre le aparecen su ficha y su secreto.
12. **Secretos sin leer:** «¿Quién no ha leído su secreto?». El máster lo sabe y avisa por su
    nombre. Al mantener pulsado el botón, el móvil cuenta como leído.
13. **Ficha:** cada jugador ve su ficha en el móvil. Cuando pierde vida o gana algo, la ficha se
    actualiza y el móvil vibra.
14. **Cambio de móvil:** entra con el mismo nombre desde otro móvil (o en otra pestaña). Lo
    recupera todo; el móvil anterior vuelve a la pantalla de entrada y el máster recibe el aviso.
15. **Guardar:** «Guarda la partida». En el móvil, «Partida guardada» → «Descargar la partida de
    Co» baja `partida_cogitador.json`.
16. **Continuar:** sal de la partida, empieza otra («Vamos a jugar a rol»). El máster pregunta si
    queréis continuar la guardada; di que sí. Resume lo ocurrido y cada jugador, al entrar con su
    nombre, recupera ficha y secreto. Prueba también «nueva aventura con los mismos personajes».
17. **Subir:** en el móvil, «Subir a Co» con el archivo descargado. El máster recibe un aviso.

**Primer intento (2026-11-26, firmware `da1a7c52…`):**
- Correcto: `cambiar_voz` (Kore), el botón de voz (Sulafat, guardada tras reiniciar), la reconexión
  con la voz nueva y los dados 2d20 y 3d100.
- `modo_rol` arrancó la página en `http://192.168.1.37`.
- A los 15 s, dos toques seguidos (interrumpir y luego, sin querer, cerrar) terminaron la partida.
- Corrección: en modo rol un toque ya no cierra; se sale manteniendo pulsado o pidiéndoselo al
  máster.

**Segundo intento (2026-11-26, commit `1f7153b`):**
- Correcto: el alta desde el móvil, el secreto en el móvil, los dados del D20 en pantalla, que un
  toque no cierre la partida, la salida manteniendo pulsado y el cambio de voz.
- Fallo: las dos tiradas del D20 se hicieron mientras Cogitador hablaba y no llegaron a Gemini
  (`Could not lock ws-client`, `clientContent text ESP_FAIL`). Mientras llega el audio de la
  respuesta, el cliente WebSocket está ocupado.
- Corrección: la tirada se guarda y se envía al terminar la respuesta (`turnComplete`). Se
  reintenta cada 0,5 s, se agrupan varias tiradas en un solo mensaje y se descartan a los 90 s o
  al cerrar la conversación.

**Tercer intento (2026-11-26, commit `06dfd94`):** una tirada hecha mientras el máster hablaba le
llegó 2 s después, al acabar su frase (`player roll delivered`). Después se añadieron los tipos de
tirada (paso 9).

**Cuarto intento (2026-11-26, commit `1e6a29d`):**
- Correcto: `preparar_tirada` a porcentaje (botón «D%») y a reserva 6d10; la tirada de reserva
  (2 éxitos) llegó al máster.
- Fallo: el máster pidió a la vez preparar la tirada y dos secretos. Solo cabían 2 peticiones, se
  perdió un secreto y Cogitador esperó 30 s sin respuesta (`tool call mostrar_secreto dropped`).
- Corrección: 8 peticiones a la vez (commit `c9b40e4`). Después se añadieron la sala de espera,
  las fichas y las partidas guardadas (pasos 10–17).

En el registro (`iris logs`), busca:
- `dice {...}` (con `"modo":"suma"`, `"porcentaje"` o `"reserva"`);
- `player roll prepared: …`;
- `voice … requested by the model` y `reconnecting with voice …`;
- `role mode on`;
- `phone page at http://…`, `player joined: …` / `player rejoined: …` y `phone notice: …`;
- `secret sent to the phone of …` o `secret kept for … (no phone yet)`;
- `sheet updated on the phone of …` o `sheet kept for …`;
- `game saved: … (N bytes)`, `game loaded (continue|same characters): …`,
  `saved game uploaded: …`;
- `player roll: …` y, justo después o al acabar la respuesta, `notes delivered`;
- `eye held in role mode; leaving the game`.

### Prueba 15 (pendiente de autorización): 1.7.0, Gemini 4 Live y máster humano por turnos

Antes de instalar, desde el PC y sin tocar el dispositivo:
`python tools/test_live_setup.py` debe dar «ACEPTADO» para `gemini-4-live` con las voces Sami y
Brio, `functionDeclarations BLOCKING` y `silenceDurationMs 500`, y para
`gemini-3.1-flash-live-preview` con Charon.

**Ojo con el modelo guardado en el dispositivo:** si tiene el override `gemini-3.1-flash-live-preview`
(pruebas 4–5), seguirá usándolo como principal. Para usar el 4, bórralo (escritura en el
dispositivo, requiere autorización): `python tools/provision_key.py --model ""`. En el arranque
debe salir `Cogitador M-01 ready (model gemini-4-live, fallback gemini-3.1-flash-live-preview,
voice Sami, …)`.

En el dispositivo, por orden:
1. **Co más ágil:** «Hola ESP» y una pregunta. Responde antes que con 1.6 y sin tono lento.
   La letra del botón de voz es **S** (Sami); al tocarlo pasa a **B** («BRIO · VIVA»).
2. **Paso al máster:** «Vamos a jugar una partida de rol». Co se despide en una frase, el ojo se
   pone ámbar (reconexión) y habla **otra persona**: el máster humano, con «2D20» a la derecha y
   la dirección del móvil abajo. En el registro: `role mode requested`, `reconnecting as the
   role master`, `notes delivered`.
3. **Presentaciones:** decidle quiénes sois y a qué queréis jugar (micrófono abierto, como
   siempre). Reparte fichas y secretos.
4. **Tiempo para leer:** sin pedir acción, sale el cartel «MIRAD VUESTRAS FICHAS» con «PULSA PARA
   CONTINUAR» y el ojo cian: el micrófono está cerrado (podéis hablar sin que conteste). Pulsad
   cuando hayáis leído.
5. **Turno por jugador:** el máster narra y dice «empieza Ana». Sale «TURNO DE ANA / Esperando la
   acción de Ana / PULSA Y HABLA». Al pulsar, el ojo se pone rojo y Ana cuenta su acción. El
   máster responde y dice «continúa» y el siguiente, con su cartel. Nadie más contesta entre
   medias.
6. **Acontecimientos:** cuando han actuado todos sale «ACONTECIMIENTOS». Al pulsar, el máster
   resuelve (puede tirar dados ocultos: `dice (hidden)` en el registro, sin panel en pantalla) y
   narra cómo cambia todo; luego otra ronda.
7. **Cartel y dados:** con un cartel en pantalla, toca «2D20»: los dados tapan el cartel y, al
   desaparecer, el cartel vuelve. El máster usa la tirada.
8. **Fin:** «Terminemos la partida». El máster narra el final, **guarda** (`game saved`) y sale
   «FIN DE LA PARTIDA / Partida guardada: … / PULSA PARA SALIR». El modo rol sigue: descargad la
   partida desde el móvil. Al pulsar el cartel vuelve Co (`end card tapped; leaving role mode`) y
   la página del móvil se cierra.
9. Si el máster intenta terminar sin guardar, el registro muestra la respuesta de error de
   `terminar_partida` y guarda antes de volver a intentarlo.
10. **Continuar otro día:** «Continúa la partida guardada». Co pasa al máster, que pregunta si
    continuar; `game loaded (continue)`.

En el registro (`iris logs`), busca además: `card armed (…)`, `waiting for the card: …`,
`listen card tapped; microphone open`, `continue card tapped`, `game over; end card armed`.

**Resultado de la primera partida (2026-12-04, 1.7.0 inicial):** voces Sami y Brio bien; continuar
y guardar una partida guardada, bien. Fallos: Sami repetía frases, el título «Leed vuestras fichas y
vuestro secreto» se cortaba, la segunda ronda empezó sin cartel, el micrófono se quedaba abierto
muchas veces tras hablar el máster, y la voz se distorsionaba al rato. Corregido en la siguiente
compilación; para repetir la prueba, deja una captura en directo durante toda la partida:
`python mosaico.py iris logs --project projects/servocraneo_gemini_direct --timeout 3600`
y busca `play{underruns=`, `model interrupted`, `model:` (lo que dice el máster) y
`card armed (0): Os toca` (el máster no pidió turno). Comprueba además:
- tras cada intervención del máster sale siempre un cartel y el ojo está cian;
- la voz no se entrecorta en narraciones largas;
- el título largo de un cartel ocupa dos líneas.

**Resultado de la segunda partida (2026-12-04, firmware `2816b521`, registro en directo):**
- Corregido: sin cortes de voz (`play{underruns=0 prebuffer=300 ms}` toda la partida), ninguna
  interrupción del máster, cartel tras cada intervención (3 veces el genérico «Os toca» porque el
  máster no pidió turno), «Acontecimientos», fin con partida guardada y vuelta a Co.
- Fallo: al empezar de cero el máster no preguntó a qué jugar e inventó ciencia ficción; cuando
  los jugadores pidieron Stormbringer **dijo** que había cambiado las fichas pero no llamó a
  `actualizar_ficha` (solo lo hizo después, con fichas de ciencia ficción que pidieron ellos).
  Además llamó a una función inexistente, `actualizar_secreto`, y los secretos no llegaron hasta
  que se lo recordaron.
- Cambios (pendientes de probar): la persona pide preguntar el juego al empezar de cero,
  reescribir todas las fichas si cambia el juego y no decir nunca que algo se ha enviado sin
  llamar a la función; una función inexistente recibe un error que dice cuál usar y que no ha
  llegado nada (`unknown function …` en el registro).

**Resultado de la tercera partida (2026-12-04, firmware `fc7e178d`, dos partidas seguidas):**
- Bien: pregunta a qué juego jugar al empezar de cero (RuneQuest, luego D&D); fichas con motivo
  personal; apertura completa (posada, cada personaje y su motivo, mensajero herido, qué está en
  juego); al cambiar a La Guerra de las Galaxias las fichas llegaron al móvil; cartel tras cada
  intervención; ninguna función inexistente; `play{underruns=0}`; fin con guardado (el máster
  intentó terminar sin guardar, recibió el error y guardó).
- Fallos: al cambiar de juego no cambió los secretos hasta que se lo pidieron; dos veces dijo en
  voz alta texto interno en inglés («I will confirm the correction…», «The final answer is
  168»); al pulsar para saltar el final de su frase y luego «Continuar», el corte de esa frase
  pendiente se tomó como voz de un jugador y salió un «Os toca» de más.
- Cambios (pendientes de probar): al cambiar de juego, secretos nuevos además de fichas; la
  persona prohíbe decir notas, razonamientos o inglés; un corte sin micrófono abierto espera la
  respuesta del máster (`previous speech cut by a note; waiting for the answer`).

## 3. Volver al firmware actual (restauración)

**Antes de instalar Cogitador** (en Vibe Mode, en la pantalla del dispositivo):

1. Comprueba en **Mis Ideas** que ESP-Claw (o la aplicación actual) aparece descargada y apunta
   su código de seis dígitos. Si no aparece, **detente**: entonces la única vía de vuelta sería
   obtener su paquete.

**Para volver** (cuando Cogitador esté instalado):

1. Con Cogitador en marcha, borra la clave del dispositivo:
   `python tools/provision_key.py --clear`
2. Entra en Vibe Mode con `python mosaico.py iris test enter-recovery --project projects/servocraneo_gemini_direct`,
   o manteniendo pulsado el botón **AI** (GPIO7) al encender.
3. En Vibe Mode: **Mis Ideas → ESP-Claw → seleccionar como aplicación de arranque**. Vibe Mode
   revalida el paquete de la NAND, reescribe tabla y aplicación, comprueba la lectura y fija el
   arranque. Si no está en la NAND: **Descargar Ideas** con su código (requiere Wi-Fi).
4. Verifica con `python mosaico.py iris device-status --project projects/servocraneo_gemini_direct --json`.
5. Si olvidaste el paso 1, revoca la clave en Google AI Studio / Cloud Console: sin cifrado de
   flash, la clave seguiría en la NVS.

**Último recurso**, solo si ni la aplicación ni Vibe Mode responden: `python mosaico.py recover`.
Puede pedir el modo ROM a mano: apagar, mantener **Boot** (GPIO61, a la izquierda del USB-C),
encender y avisar al agente. Después hay que reinstalar la aplicación desde Mis Ideas.

## 4. Auditoría de la clave de Gemini

| Vector | Estado | Detalle |
|---|---|---|
| Código fuente, sdkconfig, binarios, GitHub | Limpio | La clave no existe en compilación; escaneo del historial Git sin coincidencias |
| `.env` | Riesgo local | Texto plano en el PC, ignorado por Git; el script recomienda vaciarlo tras provisionar. Alternativa: entrada oculta |
| Argumentos de proceso | Limpio | `provision_key.py` llama a la CLI **en el mismo proceso**; la clave no aparece en ninguna línea de órdenes |
| Log de `mosaico.py` (`.codex-runs/mosaico/*/raw.log`) | Limpio | Registra la orden hija (`rpc-raw … --payload-base64-stdin`) y la respuesta (`ok`), nunca la entrada estándar |
| Gateway ESP-Iris (registro de operaciones) | Hash | Guarda `request_bytes` y `request_sha256` del payload, no el texto. Inviable de invertir para una clave aleatoria de 39 caracteres |
| Salida en consola | Limpio | Se captura y se sustituye cualquier aparición de la clave por `<redacted>` |
| Logs del dispositivo | Limpio | Solo «API key provisioned»; la URI con la clave nunca se imprime (logs del transporte WebSocket a nivel WARN) |
| Lectura remota | Imposible | No existe RPC de lectura; `status` solo devuelve `true`/`false` |
| Transporte | USB | Usa USB. El TCP emparejado no se ha verificado como cifrado |
| Flash del dispositivo | Riesgo físico | Sin cifrado NVS ni de flash (necesitarían eFuses irreversibles). Mitigación: clave exclusiva, restringida y revocable |

## 5. Recuperación ante errores (resumen verificado en el código)

| Fallo | Comportamiento |
|---|---|
| Sin Wi-Fi o sin configurar | Ojo violeta «SIN WI-FI» / «CONFIGURA WI-FI EN VIBE»; vuelve a cian cuando conecta |
| Sin clave | «SIN CLAVE»; vuelve a cian al provisionarla |
| Clave rechazada (HTTP 401/403) | «CLAVE RECHAZADA» tras los reintentos; se limpia al provisionar otra |
| TLS, DNS o servidor caído | Reintento cada 2 s; modelo alternativo tras 2 fallos; error tras 5 o 45 s en conexión |
| Corte durante la conversación, `goAway` o 10 min | Reconexión automática con `sessionResumption`; ojo ámbar hasta `setupComplete` |
| El modelo no responde | 15 s en ámbar y vuelve a escuchar |
| Audio de salida atascado | 8 s sin audio en verde y vuelve a escuchar |
| Interrupción táctil | Vacía la reproducción; descarta el resto del turno (máximo 10 s) |
| Búfer de reproducción lleno o sin datos | Contrapresión con espera de 1,5 s; silencio en vez de basura |
| Error de lectura/escritura I2S | Reintento a los 10 ms sin bloquear el resto |
| NVS de app ilegible | Ojo violeta «ERROR DE NVS»; Recovery operativo; nunca se borra |
| Fallo de audio o de memoria al arrancar | «ERROR INTERNO»; Recovery operativo |
| Setter GSP rechazado | Se reintenta en el siguiente fotograma; se registra en el diagnóstico |
| Pantalla o paquete UI no disponibles | La sesión arranca sin UI; Recovery operativo |

## 6. Primera prueba física (requiere autorización)

Desde la raíz `esp-mosaico-vibe`, con `$env:IDF_CONFIGDEP_ENABLE = "0"` y el dispositivo por USB:

```powershell
python mosaico.py iris status --all --json
python mosaico.py iris list --details --project projects/servocraneo_gemini_direct --json
python mosaico.py iris device-status --project projects/servocraneo_gemini_direct --json
python mosaico.py iris logs --snapshot --project projects/servocraneo_gemini_direct
```

Revisar la identidad, el modo, la aplicación actual y la versión de Vibe Mode, y confirmar
**Mis Ideas** (sección 3) antes de continuar. Después:

```powershell
python mosaico.py iris system-update --project projects/servocraneo_gemini_direct
python mosaico.py iris device-status --project projects/servocraneo_gemini_direct --json
python mosaico.py iris logs --snapshot --project projects/servocraneo_gemini_direct --grep cog_session
python mosaico.py iris screenshot cogitador-idle.png --project projects/servocraneo_gemini_direct --json
```

Aceptación de la instalación: el mismo Device ID pasa por normal → Vibe Mode → normal con
Boot ID nuevo, la aplicación queda sana y se ve el ojo cian. Después, la clave:

```powershell
python projects/servocraneo_gemini_direct/tools/provision_key.py --status
python projects/servocraneo_gemini_direct/tools/provision_key.py
python projects/servocraneo_gemini_direct/tools/provision_key.py --status
```

Prueba funcional: tocar la pantalla (cian → ámbar → rojo), preguntar «¿Cuánto es siete por
ocho?» (rojo → ámbar → verde con voz Charon en español), tocar mientras habla (vuelve a rojo)
y tocar para cerrar (cian). Las evidencias son `iris logs --grep "cog_session\|gemini_live"`
y `iris screenshot` en cada estado.
