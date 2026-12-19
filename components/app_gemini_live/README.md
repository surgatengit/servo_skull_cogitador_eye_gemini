# app_gemini_live

Native Gemini Live client over a secure WebSocket (no bridge). Uses
`espressif/esp_websocket_client` with the ESP-IDF CA bundle (server certificate
always verified), `espressif/cjson` (PSRAM allocator) and Mbed TLS base64.

## Protocol

- Endpoint: `wss://generativelanguage.googleapis.com/ws/google.ai.generativelanguage.v1beta.GenerativeService.BidiGenerateContent?key=…`
- On connect sends `setup`: `models/<model>`, `generationConfig.responseModalities=["AUDIO"]`,
  `speechConfig` (voice, `languageCode`), `systemInstruction`, input/output
  transcription, automatic activity detection, `contextWindowCompression.slidingWindow`
  and `sessionResumption` (with the latest handle on reconnects). With
  `config.google_search`, also `tools: [{"googleSearch":{}}]` (native Grounding with
  Google Search, executed by Google; no `toolResponse` needed). No `thinkingConfig`
  is sent (`gemini-3.8-live` rejects it; `gemini-live-1`, `gemini-4-live` and 3.1 keep their default `MINIMAL`,
  where blocking functions and `turnComplete` work as before).
- 1.7.0: `config.silence_ms` (or `app_gemini_live_set_persona()`) adds
  `automaticActivityDetection.silenceDurationMs` (server default about 800 ms). On 2.x/3.x
  models `config.legacy_voice` replaces the voice, since the Gemini 4 voices (Sami, Brio) do not
  exist there.
- Uplink: `realtimeInput.audio` (`audio/pcm;rate=16000`, base64) per 40 ms frame;
  `audioStreamEnd` when the mic pauses.
- Downlink: reassembles fragmented frames (text or binary) up to 256 KiB, then
  decodes `serverContent` (audio 24 kHz, transcripts, `interrupted`,
  `turnComplete` + `interactionStatus`), `sessionResumptionUpdate`, `goAway` and `error`.
- Non-audio parts (`text`, `thought`, `executableCode`, `codeExecutionResult`) and
  unexpected `toolCall`s are never played; they raise `APP_GL_EVT_MODEL_ACTIVITY`
  (the turn is in progress) and are logged by kind only (DEBUG).
- `groundingMetadata` (private `gl_grounding.c`): unique `webSearchQueries` and source
  domains (`groundingChunks[].web.domain`/`title`) accumulated per answer in PSRAM, read with
  `app_gemini_live_get_queries()` / `_get_sources()`, reset with `_clear_sources()`;
  raises `APP_GL_EVT_GROUNDING`. `searchEntryPoint.renderedContent` cannot be drawn on
  the device (see `docs/GOOGLE_SEARCH.md`).
- `turnComplete` with `interactionStatus: IN_PROGRESS` (spoken filler while the model keeps
  working) is reported with `event.in_progress = true`.
- `usageMetadata`: one INFO line per finished turn (`turn usage: prompt response tool thoughts total`).
- Functions (1.4.0): `config.function_declarations` (a JSON array) is declared as
  `tools[].functionDeclarations`. Since 1.7.0 each declaration without `behavior` gets
  `"behavior":"BLOCKING"` on every model except Flash Live (synchronous only): `gemini-live-1`,
  `gemini-4-live` and `gemini-3.8-live` run functions NON_BLOCKING by default, and Co's results (dice, saves)
  must arrive before the model goes on.
  - Each `toolCall.functionCalls[]` raises `APP_GL_EVT_TOOL_CALL` (`tool_id`, `tool_name`, args JSON
    in `text`).
  - `toolCallCancellation.ids[]` raises `APP_GL_EVT_TOOL_CANCEL`.
  - The owner answers with `app_gemini_live_send_tool_response()`.
- `app_gemini_live_send_image()` sends a JPEG as `realtimeInput.video` (`image/jpeg`, base64). The
  message is built in PSRAM and sent with a 3 s timeout.
- Resilience: automatic reconnect (2 s) including after a clean server close;
  after 2 failed setups the fallback model is used; after 5 a `FAILED` event asks
  the owner to disconnect.

## Contract

- `create` copies configuration and allocates RX (256 KiB) and PCM (192 KiB)
  buffers in PSRAM plus a 6 KiB TX buffer.
- `connect(key)` and `disconnect()` from one application task (the session).
  The key is copied only into the client URI; the local URI buffer is zeroized
  immediately. Transport debug logs are set to WARN so the URI is never printed.
- `send_audio()` / `send_audio_stream_end()` from any task; they share a mutex
  with `disconnect()`. The WebSocket task never takes that mutex, so stop/destroy
  cannot deadlock.
- `on_event` runs on the WebSocket task (core 0, prio 10). It may block briefly
  (playback backpressure) but must never call `disconnect()` or `destroy()`.
- Each `connect()` starts a fresh conversation (no resumption handle carried over).
- `app_gemini_live_set_voice(voice, legacy_voice)` and `app_gemini_live_set_persona(instruction,
  declarations, silence_ms)` (session task, while disconnected) change later connections;
  the session uses the second to switch between Co and the role master.
- `app_gemini_live_swap_model()` (session task, while disconnected) makes the other model the
  starting model for later connections until reboot; used by the session's silent-model watchdog.
- `app_gemini_live_get_stats()` exposes lock-free counters (frames sent/failed, messages,
  audio chunks, input transcriptions, non-audio parts, grounding messages, search queries,
  tool calls) for diagnostics.
- Grounding getters may be called from any task: a dedicated mutex guards short copies
  only and never nests with the send lock. Tests on the PC: `tools/host_tests/run.ps1`.
