<p align="center">
  <img src="docs/img/cogitador-banner.svg" alt="Cogitador M-01: servocráneo con Gemini Live para ESP-Mosaico" width="100%">
</p>

<p align="center">
  <b>Un ojo mecánico que te escucha, te responde con voz, mira por su cámara y recuerda lo que ha visto.</b><br>
  Todo dentro de un ESP-Mosaico (ESP32-S31), sin ordenador, sin servidores intermedios y sin app en el móvil.
</p>

<p align="center">
  <img alt="versión" src="https://img.shields.io/badge/versión-1.7.0-00e5ff?style=flat-square">
  <img alt="chip" src="https://img.shields.io/badge/chip-ESP32--S31-ffb300?style=flat-square">
  <img alt="IA" src="https://img.shields.io/badge/IA-Gemini%20Live-00e676?style=flat-square">
  <img alt="palabra" src="https://img.shields.io/badge/«Hola%20ESP»-local%20y%20offline-ff1744?style=flat-square">
  <img alt="licencia" src="https://img.shields.io/badge/licencia-Apache--2.0-d500f9?style=flat-square">
  <img alt="novedad" src="https://img.shields.io/badge/🆕%20RoleMaster-1.6%20beta-ffb300?style=flat-square">
</p>

---

## 🆕 Novedad: Cogitador RoleMaster 1.6, tu mesa de rol tiene un máster nuevo

<p align="center">
  <img src="docs/img/rolemaster-banner.svg" alt="Cogitador RoleMaster 1.6: el máster de rol que vive dentro de un ESP32" width="100%">
</p>

<p align="center">
  <b>Reúne a tus amigos, saca los móviles y di «Hola ESP, vamos a jugar a rol».</b><br>
  Cogitador se convierte en un <b>máster de rol de verdad</b>: inventa la aventura, pone voz a cada personaje,
  tira dados reales, reparte secretos que solo ve quien debe verlos y guarda la partida para la próxima
  noche.
</p>

<p align="center">
  <img src="docs/img/dados-critico.png" alt="Tirada 2d20 con crítico en la pantalla de Cogitador" width="200">
  <img src="docs/img/dados-porcentaje.png" alt="Tirada porcentual: decenas 40 y unidades 7, resultado 47" width="200">
  <img src="docs/img/dados-reserva.png" alt="Reserva de 6d10 con 3 éxitos resaltados en dorado" width="200">
  <img src="docs/img/dados-reserva10.png" alt="Reserva de 10d10 en dos filas con 4 éxitos" width="200">
</p>
<p align="center"><sub>Suma con crítico, porcentaje, reserva de 6 dados y reserva de 10 dados: los tres sistemas de dados del juego de rol, en la pantalla redonda de Cogitador (capturas del simulador oficial).</sub></p>

### 🎭 Un máster que no se cansa nunca

| | Qué hace | Por qué mola |
|---|---|---|
| 🎙️ | **Narra e interpreta** | Un máster **humano y cercano**, con énfasis y humor, que cambia de tono, ritmo y actitud para el villano, el posadero o el monstruo de la cripta. |
| 🃏 | **Turnos con cartel** | El máster dice «empieza Ana» y en pantalla sale **«Turno de Ana»**: el micrófono se cierra y podéis pensar y debatir sin que conteste. Ana pulsa, cuenta su acción y le toca al siguiente. Cuando habéis actuado todos, **«Acontecimientos»**: pulsáis y el máster resuelve, con tiradas ocultas si hace falta. |
| 🎲 | **Dados reales, sin trampas** | Salen del **generador aleatorio por hardware** del chip, animados en pantalla: **crítico en dorado, pifia en rojo**. Tres sistemas: **suma** (2d20, 3d6…), **porcentaje** (d100 con decenas y unidades) y **reserva** (hasta **10 dados**, contando éxitos). |
| 👆 | **Tira tú mismo** | El máster prepara tu tirada según tu habilidad y el botón de la pantalla lo dice («2D20», «D%», «6D10»). Tocas, ruedan los dados y el máster lo recibe al instante, aunque esté hablando. |
| 📱 | **Tu móvil, tu secreto** | Cada jugador abre una dirección en su móvil, escribe su nombre y recibe **solo lo suyo**. El secreto sale borroso y solo se lee **manteniendo pulsado**. Sin app y sin cuentas: funciona en la Wi‑Fi de casa. |
| 📜 | **Ficha de personaje viva** | Tu ficha (atributos, vida, equipo) siempre a mano en el móvil. Cuando te hieren o encuentras algo, el máster la actualiza y **el móvil vibra**. |
| 🚪 | **Sala de espera** | El máster os da la dirección y espera. Cada vez que alguien entra, le da la bienvenida. ¿Alguien llega tarde o se le acaba la batería? Entra con su nombre y **recupera su ficha y sus secretos**. |
| 👀 | **Nadie se queda atrás** | El máster sabe **quién no ha leído su secreto** y le avisa por su nombre antes del momento clave. |
| 💾 | **Guarda y continúa** | «Guarda la partida»: resumen de la historia, fichas, secretos y tipo de dados quedan **en Cogitador**. Otro día eliges **continuar**, o empezar **una aventura nueva con los mismos personajes**. |
| 📂 | **Tus partidas, en un archivo** | Desde el móvil **descargas** la partida como archivo y **subes** otra cuando quieras: guarda todas las campañas que quieras. |

<p align="center">
  <img src="docs/img/movil-ficha-secreto.jpg" alt="La página del móvil: ficha de personaje y secreto borroso" width="260">
  &nbsp;&nbsp;&nbsp;
  <img src="docs/img/secreto-pantalla.png" alt="Tarjeta de secreto en la pantalla de Cogitador para un jugador sin móvil" width="300">
</p>
<p align="center"><sub>A la izquierda, lo que ve Ana en su móvil: su ficha y un secreto que solo se lee manteniendo pulsado. A la derecha, el plan B para quien no tiene móvil: el secreto sale en la pantalla de Cogitador hasta que la toca.</sub></p>

### 🕹️ Así se juega

1. **«Hola ESP, vamos a jugar a rol».** Co se despide y entra el **máster**, otra voz y otra personalidad. Os pregunta quiénes sois y a qué queréis jugar (o propone una aventura corta).
2. **Sacad los móviles.** Abrid la dirección que sale en la pantalla (`MÓVIL: 192.168.…`) y escribid vuestro nombre.
3. **Fichas y secretos.** El máster crea vuestros personajes y os manda a cada uno su ficha y un secreto. Sale el cartel **«Mirad vuestras fichas»**: leed con calma y pulsadlo cuando estéis listos.
4. **La aventura empieza** con una presentación: dónde estáis, quiénes sois y qué os obliga a actuar.
5. **Turnos con cartel.** Cuando el máster calla, el micrófono se cierra y sale un cartel, por ejemplo **«Turno de Ana»**. Podéis hablar entre vosotros sin que conteste; Ana pulsa el cartel y cuenta su acción. Cuando habéis actuado todos, **«Acontecimientos»**. Si algo es arriesgado, el máster tira o te prepara la tirada para que **toques el botón de dados**.
6. **Final.** Al terminar, el máster guarda la partida y sale **«Fin de la partida»**: descargadla desde el móvil si queréis y pulsad el cartel para volver con Co. La próxima vez: «vamos a jugar a rol» → «continuar».

Para salir antes de tiempo, **mantén el dedo 1,5 s** sobre el ojo o pídeselo al máster.

> [!IMPORTANT]
> **RoleMaster está en beta.** Ya se ha probado en el dispositivo con varias partidas: voces, dados en
> los tres sistemas, fichas y secretos en el móvil, turnos con cartel, guardar y cargar. Viene incluido en
> el firmware 1.7.0 de la [Guía A](#🅰️-guía-a-tengo-un-esp-mosaico-nuevo-y-quiero-instalar-cogitador).

---

## ✨ Qué es Cogitador M-01

El Cogitador M-01 (para los amigos, **Co**) convierte la placa **ESP-Mosaico** en un **servocráneo conversacional**: la pantalla redonda
se transforma en un ojo mecánico a pantalla completa, y detrás hay **Gemini Live**, la IA de voz en
tiempo real de Google. Le dices **«Hola ESP»** y conversas con él como con una persona: le preguntas,
te contesta con voz natural, le interrumpes con un toque y, si le preguntas **«¿qué ves?»**, hace una
foto con su cámara y te la describe.

<p align="center">
  <img src="docs/img/ojo-simulador.png" alt="El ojo de Cogitador en reposo, con el contador de fotos" width="300">
  &nbsp;&nbsp;
  <img src="docs/img/galeria-simulador.png" alt="La galería de fotos de Cogitador" width="300">
</p>
<p align="center"><sub>El ojo en reposo (arriba a la izquierda, el número de fotos guardadas) y la galería. Capturas del simulador oficial, con la misma interfaz que el dispositivo.</sub></p>

### El ojo habla con colores

<p align="center">
  <img src="docs/img/cogitador-states.svg" alt="Estados del ojo: reposo cian, escucha rojo, piensa ámbar, habla verde, aviso violeta" width="640">
</p>

| Color | Qué significa |
|---|---|
| 🔵 **Cian** | En reposo: espera «Hola ESP» o un toque |
| 🔴 **Rojo** | Te está escuchando |
| 🟠 **Ámbar** | Conectando, pensando o haciendo una foto («OBSERVANDO») |
| 🟢 **Verde** | Te está respondiendo (el iris late con su voz) |
| 🟣 **Violeta** | Aviso: falta Wi-Fi, falta la clave o hay un error (lo pone en pantalla) |

## 🚀 Lo que hemos conseguido

| | Ventaja | Por qué importa |
|---|---|---|
| 🗣️ | **Conversación de voz en tiempo real** | Gemini Live directo desde el chip por WebSocket seguro. Sin PC, sin nube propia, sin app: enchufar y hablar. |
| 👂 | **«Hola ESP» en local** | La palabra de activación se reconoce **dentro del dispositivo** (ESP-SR WakeNet). Hasta que la oye, no se envía ni un segundo de audio. |
| ✋ | **Interrumpible con un toque** | Si se enrolla, tocas la pantalla y calla al instante. Otro toque cierra la conversación. |
| 👁️ | **Visión bajo demanda** | Pregúntale «¿qué ves?»: hace la foto, la recorta, gira y comprime **por hardware** (JPEG de unos 15 KB en torno a un segundo) y Gemini la describe. |
| 🖼️ | **Galería de recuerdos** | Guarda las **10 últimas fotos** en su memoria flash, aunque lo apagues. Toca el contador para verlas, ‹ › para pasar, **X** para volver y **mantén la X 1,5 s** para borrarlas todas. |
| 🔒 | **Privacidad y seguridad** | Las fotos no salen del aparato (Gemini solo recibe la que te describe). La clave de Gemini **no está** en el código, el binario ni GitHub: se guarda en el propio dispositivo y no se puede leer desde fuera. |
| 🔁 | **Robusto** | Reconexión automática, modelo de reserva si el principal falla, avisos claros en pantalla y modo de recuperación siempre disponible. |
| 🎲 | **Modo rol (RoleMaster, 1.6.0)** | Di «vamos a jugar a rol» y Cogitador hace de **máster**: explica las reglas, crea los personajes, interpreta a cada uno con su propia voz y pide tiradas. Los dados son **reales** (generador aleatorio del chip) y salen animados en pantalla, con crítico y pifia. Sirve para tres tipos de juego: dados que se **suman** (2d20, 3d6), **porcentaje** (d100 con dos d10) y **reserva** (hasta 10 dados contando éxitos). Cada jugador entra desde su **móvil** y ve allí su **ficha** y sus **secretos**; la partida se **guarda** en Cogitador para continuarla otro día, y se puede descargar o subir como archivo. |
| 🤫 | **Secretos en el móvil** | En modo rol, cada jugador abre en su móvil la dirección que sale en pantalla, escribe su nombre y recibe **solo sus secretos**. Si alguien no tiene móvil, el suyo sale en pantalla hasta que la toca. |
| 🎙️ | **Voces de Gemini 4** | Sami (serena) y Brio (más viva), del plan gratuito de Gemini 4 Live. Se cambian pidiéndoselo, tocando el círculo de arriba a la derecha o por USB. Con el modelo de reserva habla con Charon. |
| 🔎 | **Google Search opcional** | Puede buscar en Google datos recientes (desactivado por defecto: el plan gratuito agota la cuota). |
| 💸 | **Coste cero para empezar** | Funciona con el **plan gratuito** de Gemini (con sus límites de uso). |
| 🧪 | **Hecho con rigor** | Tests en PC, simulador de la interfaz, parches documentados y probados en el hardware real, y una copia mínima del BSP oficial que arregla la memoria DMA de la pantalla. |

> [!NOTE]
> **Limitación conocida:** después de instalar un firmware (o de un reinicio por software), la cámara
> no hace fotos hasta que **apagas y enciendes con el botón de encendido**. El resto funciona igual.
> Está investigado y documentado en [docs/INSTALL.md](docs/INSTALL.md) (prueba 13).

---

## 🅰️ Guía A: tengo un ESP-Mosaico nuevo y quiero instalar Cogitador

Para quien tiene el ESP-Mosaico tal como viene de fábrica (con ESP-Claw) y actualizado.
No hace falta saber programar: solo copiar y pegar unas órdenes. Tiempo: unos 20 minutos.

### Lo que necesitas

- Un ordenador con **Windows 10/11** (en Mac o Linux los pasos son casi iguales).
- Un **cable USB-C de datos** (algunos cables solo cargan; si el PC no lo detecta, prueba otro).
- Una red **Wi-Fi** con Internet.
- Una **cuenta de Google** para crear tu clave gratuita de Gemini.
- Acceso a este repositorio en GitHub (si es privado, pide al propietario que te invite).

### Paso 1. Instala Python y Git (solo la primera vez)

1. Descarga **Python 3.10 o superior** desde <https://www.python.org/downloads/>. Al instalarlo,
   **marca la casilla «Add python.exe to PATH»**.
2. Descarga **Git** desde <https://git-scm.com/download/win> e instálalo con las opciones por defecto.
3. Abre **PowerShell** (botón Inicio → escribe «PowerShell» → Intro) y comprueba que ambos responden:

```powershell
python --version
```

```powershell
git --version
```

### Paso 2. Descarga las herramientas oficiales y este proyecto

Copia y pega estas órdenes en PowerShell, una a una. Crean la carpeta `esp-mosaico-vibe` en tu
carpeta de usuario.

```powershell
git clone https://github.com/esp-mosaico/esp-mosaico-vibe.git
```

```powershell
cd esp-mosaico-vibe
```

```powershell
git submodule update --init submodule/esp-mosaico-utils
```

```powershell
git clone https://github.com/surgatengit/servo_skull_cogitador_eye_gemini.git projects/servocraneo_gemini_direct
```

### Paso 3. Descarga el firmware ya compilado

1. Entra en la página de **[Releases](https://github.com/surgatengit/servo_skull_cogitador_eye_gemini/releases/latest)**
   de este repositorio.
2. Descarga el archivo **`cogitador-m01-v1.7.0.irisfw`**.
3. Guárdalo dentro de la carpeta `esp-mosaico-vibe\projects\servocraneo_gemini_direct`.

> [!TIP]
> No necesitas instalar ESP-IDF ni compilar nada: el archivo `.irisfw` ya trae todo (aplicación, ojo y
> modelo de «Hola ESP»).

### Paso 4. Antes de instalar: apunta cómo volver

En la pantalla del ESP-Mosaico, entra en **Mis Ideas** y comprueba que aparece **ESP-Claw**
(código **100000**). Lo necesitarás si algún día quieres volver a dejarlo de fábrica (Guía B).

### Paso 5. Instala Cogitador

1. Conecta el ESP-Mosaico al ordenador con el cable USB-C y enciéndelo.
2. En PowerShell, dentro de `esp-mosaico-vibe`, ejecuta:

```powershell
python mosaico.py iris system-update --bundle projects/servocraneo_gemini_direct/cogitador-m01-v1.7.0.irisfw
```

3. La primera vez tardará un poco más (descarga sus herramientas). Espera a ver
   **`iris system-update: succeeded`**. No desconectes el cable mientras tanto.
4. **Apaga y enciende** el ESP-Mosaico con su botón de encendido. Así la cámara arranca bien.

> [!WARNING]
> No uses `python mosaico.py recover` ni `iris app-update`: no hacen falta en un equipo nuevo y
> `app-update` no funciona con este proyecto.

### Paso 6. Wi-Fi

Cogitador usa el Wi-Fi que ya tenga guardado el ESP-Mosaico (el mismo que usaba ESP-Claw). Si el ojo se
pone **violeta** con «SIN WI-FI», configura la red desde **Vibe Mode** en la pantalla del dispositivo
(mantén pulsado el botón **AI** mientras lo enciendes para entrar).

### Paso 7. Crea tu clave de Gemini y guárdala en el dispositivo

1. Entra en <https://aistudio.google.com/apikey> con tu cuenta de Google y pulsa **Create API key**.
   Copia la clave (empieza por `AIza…`). **No la compartas con nadie.**
2. Con el ESP-Mosaico conectado por USB, ejecuta:

```powershell
python projects/servocraneo_gemini_direct/tools/provision_key.py
```

3. Pega la clave cuando te la pida (no se verá al escribir) y pulsa Intro. Debe responder que la clave
   está guardada.

### Paso 8. ¡A hablar!

Di **«Hola ESP»** o toca la pantalla. El ojo se pone ámbar mientras conecta y rojo cuando te escucha.
Prueba con:

- «¿Quién eres?»
- «¿Qué ves?» (hace una foto con la cámara de la izquierda)
- Toca el número de arriba a la izquierda para ver la galería de fotos.
- «Vamos a jugar una partida de rol» (1.6.0): sigue las indicaciones del máster y abre en el móvil
  la dirección que aparece abajo en la pantalla.

---

## 🅱️ Guía B: quiero volver a dejarlo de fábrica (ESP-Claw)

Para quien tiene Cogitador instalado y quiere dejar el ESP-Mosaico como venía, con el último firmware
oficial. Tus Ideas descargadas, el Wi-Fi y Vibe Mode se conservan.

### Paso 1. Borra tu clave de Gemini del dispositivo

Con Cogitador en marcha y conectado por USB, en PowerShell dentro de `esp-mosaico-vibe`:

```powershell
python projects/servocraneo_gemini_direct/tools/provision_key.py --clear
```

Así tu clave no se queda guardada en el aparato.

### Paso 2. Entra en Vibe Mode

Apaga el ESP-Mosaico. **Mantén pulsado el botón AI** y, sin soltarlo, enciéndelo. Suelta el botón
cuando veas el menú de Vibe Mode.

### Paso 3. Elige ESP-Claw

1. En la pantalla: **Mis Ideas → ESP-Claw → seleccionar como aplicación de arranque**.
2. Si ESP-Claw no aparece: **Descargar Ideas** e introduce el código **100000** (necesita Wi-Fi).
   Así se descarga la última versión oficial.
3. Vibe Mode comprueba el paquete, lo instala y reinicia. Cuando arranque ESP-Claw, ya está como de
   fábrica.

### Paso 4 (recomendado). Revoca la clave

Entra en <https://aistudio.google.com/apikey> y borra la clave que creaste para Cogitador. Es lo más seguro
si el dispositivo va a cambiar de manos.

> [!IMPORTANT]
> **Solo si el dispositivo no arranca ni en ESP-Claw ni en Vibe Mode**, existe un último recurso:
> `python mosaico.py recover`. Léete antes la sección 3 de [docs/INSTALL.md](docs/INSTALL.md).

---

## 🧭 Documentación

| Documento | Contenido |
|---|---|
| [docs/HANDOFF.md](docs/HANDOFF.md) | Estado actual del proyecto y cómo retomarlo |
| [docs/INSTALL.md](docs/INSTALL.md) | Instalación, restauración, auditoría de seguridad y todas las pruebas físicas |
| [docs/DESIGN.md](docs/DESIGN.md) | Diseño, requisitos y decisiones |
| [docs/MODULOS.md](docs/MODULOS.md) | Ficha de los módulos y del hardware, con lo confirmado en el dispositivo |
| [docs/GOOGLE_SEARCH.md](docs/GOOGLE_SEARCH.md) | Google Search: fuentes, cuotas, costes y pensamiento |
| [docs/RESEARCH.md](docs/RESEARCH.md) | Proyectos de referencia y propuesta por fases |
| [docs/ROADMAP.md](docs/ROADMAP.md) | Ampliaciones futuras (Extended Thinking, base magnética…) |

## 🛠️ Para desarrolladores

### Componentes

| Componente | Responsabilidad |
|---|---|
| [`app_cogitador_eye`](components/app_cogitador_eye/README.md) | Ojo mecánico GSP (iris, parpadeo, colores, toque, galería, hasta 10 dados, secretos, botones de voz y de dados); también corre en el simulador |
| [`app_cogitador_session`](components/app_cogitador_session/README.md) | Máquina de estados de la conversación; herramientas `capturar_imagen`, `consultar_modulos`, `animar_luces`, `tirar_dados`, `preparar_tirada`, `cambiar_voz`, `modo_rol`, `mostrar_secreto`, `estado_jugadores`, `actualizar_ficha`, `guardar_partida` y `cargar_partida`; galería |
| [`app_gemini_live`](components/app_gemini_live/README.md) | Cliente Gemini Live por WSS (setup, audio, imágenes, herramientas, reanudación, grounding) |
| [`app_camera`](components/app_camera/README.md) | Fotos bajo demanda: cámara izquierda, reset del sensor, PPA y JPEG por hardware |
| [`app_lights`](components/app_lights/README.md) | Efectos en los 6 LED del módulo de interacción con su driver oficial |
| [`app_modules`](components/app_modules/README.md) | Qué módulo hay en cada ranura, con el gestor de módulos oficial del BSP; aviso en pantalla y respuesta para Co |
| [`app_photos`](components/app_photos/README.md) | Últimas 10 fotos en la partición `photos` |
| [`app_rol_web`](components/app_rol_web/README.md) | Página del móvil para los secretos del modo rol (solo mientras dura) |
| [`app_audio`](components/app_audio/README.md) | ES8311: captura 48k→16k y reproducción 24k→48k |
| [`app_wake`](components/app_wake/README.md) | «Hola ESP» local (ESP-SR WakeNet10 `wn10_es_holaesp`), solo en reposo |
| [`app_wifi`](components/app_wifi/README.md) | Estación Wi-Fi con las credenciales de Vibe Mode |
| [`app_secrets`](components/app_secrets/README.md) | Clave de API en NVS propio + RPC privada de provisión |
| [`app_config`](components/app_config/README.md), [`app_display`](components/app_display/README.md) | Plantilla: Wi-Fi compartido y pantalla CO5300 |

### Requisitos

Este repositorio va en `esp-mosaico-vibe/projects/servocraneo_gemini_direct/` (usa
`../../submodule/esp-mosaico-utils` y `../../submodule/esp-mosaico-bsp`), con ESP-IDF en el commit
`7b9cc1ac79f865983f59bb8ff3ff43eb74ff1dbe` para `esp32s31`.

Usa el BSP oficial del submódulo tal cual (desde `9221601`: DMA directo de PSRAM en la pantalla y
secuencia de `CAM_RESET`/PWDN en la cámara). Ya no hay copias en `third_party/`. Los submódulos no se
modifican.

### Compilar, simular e instalar (desde la raíz del espacio de trabajo)

> **Si la ruta del espacio de trabajo tiene espacios** (p. ej. `1 proyectos`), desde GSP 1.12.1 la
> compilación dentro de `build/` falla al enlazar. Usa `pwsh -File projects/servocraneo_gemini_direct/tools/build_bundle.ps1`
> (compila en `C:\cogitador-build`) e instala con
> `python mosaico.py iris system-update --bundle C:\cogitador-build\servocraneo_gemini_direct-system-update.irisfw`.

```powershell
$env:IDF_CONFIGDEP_ENABLE = "0"   # la ruta del espacio de trabajo contiene espacios
python submodule/esp-mosaico-utils/mosaico-tools/skills/idf-low-noise-build/scripts/idf_low_noise_build.py --project projects/servocraneo_gemini_direct --idf-path C:\esp\esp-idf-master build
python mosaico.py project sim --project projects/servocraneo_gemini_direct --interactive
python mosaico.py iris system-update --project projects/servocraneo_gemini_direct
```

- Tests en PC: `tools/host_tests/run.ps1`.
- El bootloader no se compila: las aplicaciones usan el bootloader retenido de Vibe Mode.
- `app-update` no sirve en este dispositivo (`recovery_required`): usa siempre `system-update`.
- Nunca subas `.env`, claves, tokens, `sdkconfig` ni binarios (`.gitignore` los excluye). Los
  firmware compilados se publican solo como *Releases*.

---

<p align="center"><sub>Hecho con 🔧 y ☕ para ESP-Mosaico · Apache-2.0</sub></p>
