# app_audio

ES8311 audio for Cogitador M-01 on the BSP's shared 48 kHz / 16-bit / stereo I2S bus.
Depends on `esp-mosaico-bsp` (codec devices), FreeRTOS and esp_timer.

```
MIC  48k stereo → louder slot → 47-tap FIR (7 kHz) ÷3 → 16 kHz mono, 640-sample frames → on_mic()
SPK  ring 24 kHz (8 s, PSRAM) → 47-tap polyphase FIR ×2 (11 kHz) → 48 kHz → stereo → I2S TX
```

## Contract

- `app_audio_start(&cfg)`: singleton, once. Opens both codec devices and starts
  `cog_mic` (prio 18) and `cog_play` (prio 19) on core 1.
- `on_mic(pcm, 640, ctx)` runs on the capture task every 40 ms while enabled
  (`app_audio_set_mic_enabled`). Keep it short; `pcm` is valid only during the call.
- `app_audio_play(pcm24k, n, timeout_ms)`: single producer. Blocks while the ring
  is full; returns `ESP_ERR_TIMEOUT` (remaining samples dropped) after the timeout.
- Jitter buffer (1.7.0): Gemini 4 Live streams speech at about real time (3.x
  models ran tens of seconds ahead), so Wi-Fi jitter emptied the ring mid-word and
  the zero padding sounded like distortion. Playback now starts once
  `prebuffer_ms` is queued (default 300, Kconfig `COGITADOR_PLAYBACK_PREBUFFER_MS`)
  or the stream has stalled for 250 ms (its end). If the ring runs dry while the
  stream is still arriving, playback pauses until it refills and the threshold
  grows by 200 ms, up to `prebuffer_max_ms` (1200); each clean answer shrinks it by
  100 ms. `app_audio_get_play_stats()` reports underruns and the current threshold.
- `app_audio_flush_playback()`, `app_audio_is_playing()` (queued audio or within
  `playback_tail_ms`, default 300 ms) and `app_audio_output_level()` (0..100) are
  lock-free and callable from any task.
- Cross-task state uses GCC `__atomic` builtins; the ring is single-producer /
  single-consumer. Buffers are instance-owned; no large stack arrays.
- Defaults: mic gain 24 dB (30 dB saturated in hardware tests), volume 70 (Kconfig `COGITADOR_MIC_GAIN_DB`, `COGITADOR_SPEAKER_VOLUME`).

## Limits

No acoustic echo cancellation: the BSP configures the ES8311 without a DAC
reference. The session therefore mutes the uplink while playing (phase 1).
