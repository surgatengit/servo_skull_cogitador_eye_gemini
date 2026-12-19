# Cogitador M-01 — ideas pendientes

Nada de esto está implementado. Cada punto necesita la confirmación del propietario y su rama.

## 1. Gemini Live 1 y Gemini Live Duplex 1 (salieron el 2026-12-16)

Revisado el 2026-12-19 con la documentación oficial
([Live 1](https://aistudio.google.com/docs/models/gemini-live-1),
[Duplex 1](https://aistudio.google.com/docs/live-api/duplex),
[límites](https://aistudio.google.com/docs/rate-limits)).

**`gemini-live-1`: el sucesor natural de `gemini-4-live`.**
- Mismo protocolo que usamos (`BidiGenerateContent`). Según la guía, basta con cambiar el nombre del
  modelo y atender `GoAway`.
- Diferencias: el audio proactivo va siempre activo (enviar `proactive_audio:false` da error) y
  desaparece el diálogo afectivo.
- Plan gratuito: 5 sesiones a la vez, 20 peticiones al día.
- Prueba propuesta: ponerlo como modelo alternativo y comparar latencia, español y uso de funciones.

**`gemini-live-duplex-1`: dúplex completo de verdad**, con interrupciones, «ajá» y vídeo a 1 fps
mientras habla. Hoy no encaja con Cogitador:
- **Otro protocolo** (Live Interactions API: `POST /v1beta/interactions` y después
  `wss://…/v1beta/interactions/live`, con eventos distintos). Habría que reescribir `app_gemini_live`.
- **Exige cancelación de eco.** Sin ella el modelo se oye a sí mismo, y el ES8311 del BSP no da
  referencia (ver punto 2).
- Hay que mandar silencio cada 100–500 ms aunque no se hable, o la sesión se para.
- Funciones solo asíncronas: el modelo sigue hablando mientras corren y puede dar por hecho un resultado.
- Pensado para inglés: el español «puede variar».
- Plan gratuito: **5 sesiones al día y 1 a la vez**. De pago, se cobra por minuto de sesión
  (0,09 $/min), con los silencios incluidos.
- Las condiciones de la API exigen el plan de pago para ofrecer clientes a usuarios del EEE. El uso
  personal del dueño probablemente no cuenta como ofrecerlo, pero no está confirmado.

`gemini-4-live` y `gemini-3.1-flash-live-preview` no tienen fecha de retirada.

## 2. Interrumpir hablando (requisito previo de Duplex)

El BSP fija `no_dac_ref = true`: no hay referencia del altavoz por hardware. Por eso hoy Co solo se
interrumpe con un toque. Hay tres opciones, de más barata a más cara:
1. «Hola ESP» como palabra de interrupción mientras habla (WakeNet aguanta mejor su propio eco).
2. Referencia por software: pasar a esp-sr AFE las muestras que mandamos al altavoz, con un retardo
   medido. Riesgos: alineación, RAM interna y CPU.
3. Referencia por hardware: iniciar el ES8311 desde `app_audio` con `no_dac_ref = false` (hay que
   comprobar el cableado).

## 3. Seguimiento de movimiento para orientar el iris

Idea de [jamiryo-desktop-buddy](https://github.com/ersan-oz/jamiryo-desktop-buddy) (MIT):
1. Reducir cada fotograma a una rejilla de luminancia de 32×24 a 3–5 Hz.
2. Restar el fotograma anterior y la mediana.
3. Calcular el centroide de las zonas que cambian y moverlo al iris con suavizado.

El obstáculo es que la cámara tendría que quedarse abierta: más DMA, más consumo y el LED encendido.
Solo tendría sentido en reposo y con alimentación externa.

## 4. Base magnética de alimentación (contactos traseros de 5 V y GND)

Antes de diseñar hay que comprobar en el esquema:
- a qué raíl van los contactos y qué corriente admiten;
- que la base no realimente el USB del PC;
- la polaridad mecánica;
- que los imanes no saturen los magnetómetros del BSP;
- que la fuente no meta ruido en el audio.

Después, opcionalmente, leer el BQ27220 para mostrar la carga en el ojo.
