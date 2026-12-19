# Cogitador M-01 GEMINI DIRECT — cómo retomar el desarrollo

Actualizado: **2026-12-19**. Empieza por aquí. Detalle en [DESIGN.md](DESIGN.md) (arquitectura),
[INSTALL.md](INSTALL.md) (instalación y pruebas físicas) y [MODULOS.md](MODULOS.md) (hardware y
módulos). Ideas futuras: [ROADMAP.md](ROADMAP.md).

## Estado

- `main` = **1.7.0** (Release publicada). Rama `feat/bsp-9221601`, PR #7 abierto sin fusionar:
  - BSP oficial `9221601`, sin copia propia;
  - detección de módulos en las dos ranuras (`consultar_modulos`);
  - luces del Interaction (`animar_luces`);
  - ojo con parpadeo de diafragma (`tools/eye_shutter.py` genera su geometría).
- Probado en el dispositivo: voz, fotos (también tras reiniciar), rol, módulos y luces.
- Repositorio: `github.com/surgatengit/servo_skull_cogitador_eye_gemini` (privado).
- Dispositivo: ESP-Mosaico, Device ID `4553502d4952495301001c2904d11390`, Vibe Mode 0.5.1.
- Modelo: `gemini-live-1` (voz Sami); alternativo `gemini-4-live`, que también entra si se agota
  el cupo gratuito diario del Live 1 (20 peticiones).
- Clave de API en la NVS del dispositivo (`cog_secret`), nunca en el repo.

## Entorno y comandos

- ESP-IDF en `C:\esp\esp-idf-master` (`7b9cc1ac`, 6.2), objetivo `esp32s31`.
- Python 3.13, GitHub CLI como `surgatengit`.
- **La ruta tiene espacios** (`1 proyectos`). Por eso GSP 1.12.1 no enlaza dentro del proyecto y se
  compila en una carpeta sin espacios (`C:\cogitador-build`, se crea sola).

Compilar (desde el proyecto):

```powershell
pwsh -File tools/build_bundle.ps1
```

Instalar (desde la raíz `esp-mosaico-vibe`; **solo con autorización**):

```powershell
python mosaico.py iris system-update --bundle C:\cogitador-build\servocraneo_gemini_direct-system-update.irisfw
```

Simulador (MSVC; activa antes el entorno de ESP-IDF):

```powershell
Set-Location C:\esp\esp-idf-master; . .\export.ps1; Set-Location -
python mosaico.py project sim --project projects/servocraneo_gemini_direct --interactive
```

Estado y registros:

```powershell
python mosaico.py iris device-status --json
python mosaico.py iris logs --timeout 240
```

Pruebas en PC: `powershell -File tools/host_tests/run.ps1`.

## Reglas acordadas con el propietario

1. **Ninguna escritura en el dispositivo sin «autorizo» en el chat** (instalar, reiniciar, clave,
   modelo). Leer es libre.
2. Solo `python mosaico.py` toca el dispositivo. Nunca `idf.py flash`, `esptool` en escritura,
   borrado de flash ni eFuses.
3. Instalar con `iris system-update`. `app-update` falla con `recovery_required`. **No ejecutes
   `recover` para arreglarlo.**
4. Rama por tarea, commits con `Co-Authored-By`, push y PR solo en este repo y cuando lo pide el
   propietario. Fusión a `main` solo si lo pide. Antes de cada push, busca secretos.
5. No modificar submódulos, `managed_components`, otros proyectos ni el repo padre.
6. Sin CI en GitHub ni publicación en Ideas salvo petición expresa.
7. Todo en español de España. El nombre es Cogitador o Co.
8. Documentación mínima: lo concluido y sin riesgo futuro se borra.

## Mapa del código

| Componente | Qué hace |
|---|---|
| `main/main.c` | Arranque y composición; NVS ilegible → ojo violeta, nunca borra |
| `app_cogitador_eye` | Ojo GSP (`ui/main.json`) a 30 fps, galería, dados, carteles |
| `app_cogitador_session` | Estados, funciones de Co, vigilantes, `diag` cada 5–10 s |
| `app_gemini_live` | Cliente WSS del protocolo Live |
| `app_audio` | ES8311 a 48 kHz; búfer de reproducción adaptativo 300–1200 ms |
| `app_camera`, `app_photos` | Foto bajo demanda y galería de 10 fotos |
| `app_modules`, `app_lights` | Módulos de las ranuras y LED del Interaction |
| `app_wake` | «Hola ESP» (WakeNet) en reposo |
| `app_wifi`, `app_secrets`, `app_config`, `app_rol_web` | Wi-Fi, clave, ajustes, página del móvil para el rol |

## Trampas conocidas

- **Memoria interna.** Vigila `largest=` en el `diag`: el bloque libre más grande en reposo ha bajado de
  63 KB a unos 40–47 KB (gestor de módulos y luces). Por debajo de ~8 KB el ojo se congela. Las
  pilas de tareas **no** pueden ir a PSRAM: la sesión lee la NVS y una pila en PSRAM provoca una
  aserción con la caché apagada.
- **La cámara parchea ESP-IDF.** Al configurar, `mosaico_module_camera` aplica un parche al driver DVP
  en `C:\esp\esp-idf-master` (decisión del propietario). Compruébalo con
  `git -C C:\esp\esp-idf-master status`.
- **Cámara:** USB Serial/JTAG desactivado (comparte pines) y formato 1280×720 a 25 fps; a 15 fps no
  entrega fotogramas.
- Cambiar `sdkconfig.defaults` no afecta a un `sdkconfig` ya generado: bórralo y recompila.
- Conecta y quita módulos con el Cogitador apagado.
- Avisos inofensivos del log: `GPIO isr service already installed`, `present_te … overrun`,
  `dl::Model minimize()`, y el aviso de que la app no cabe en `vibe_mode`.

## Pendiente

- Fusionar el PR #7 cuando lo decida el propietario.
- Gemini Live Duplex 1 (2026-12-16): evaluado, no encaja hoy; ver [ROADMAP.md](ROADMAP.md).
- Google Search sigue apagado por cuota (`tools/test_live_setup.py`, [GOOGLE_SEARCH.md](GOOGLE_SEARCH.md)).
