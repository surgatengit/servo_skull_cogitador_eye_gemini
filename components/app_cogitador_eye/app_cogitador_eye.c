// SPDX-License-Identifier: Apache-2.0

#include "app_cogitador_eye.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bundle_gsp.h"
#include "secret_text.h"

/* Scene geometry (authored in ui/main.json; keep in sync). */
#define EYE_TICK_MS            33
#define EYE_DT                 (EYE_TICK_MS / 1000.0f)
#define IRIS_HOME              130      /* iris top-left when centred */
#define IRIS_MAX_OFFSET        58.0f    /* radial gaze limit inside the socket */
#define IRIS_HALF              110      /* iris radius; pupil centre in iris space */
#define PUPIL_MIN              50
#define PUPIL_MAX              130
/* Blink shutter, drawn as a flipbook of SHUTTER_SETS camera diaphragms. Each set is six
 * blades (thick GSP lines) whose inner edges form a hexagon, rotated 10 degrees more than the
 * previous set. GSP shapes cannot rotate, so each blink step shows the set that matches its
 * closure: the hexagon turns as it closes. Hidden sets cost no rendering. Painting order
 * cannot close the overlap cycle (blade 5 is painted last but blade 0 lies over it), so
 * edge 5 stops at their vertex and the part of edge 0 over blade 5 is painted again. */
#define SHUTTER_SETS           4
#define SHUTTER_PIECES         13       /* per set: 6 blades, 6 edge lines and edge0 again */
#define GLOW_LEVELS            8.0f     /* quantized glow brightness steps */
#define GLOW_MIN_TICKS         3        /* >= ~100 ms between glow repaints */
/* Gallery X (gallery_close button hit area in ui/main.json; keep in sync). */
#define CLOSE_X0               206
#define CLOSE_X1               274
#define CLOSE_Y0               0
#define CLOSE_Y1               64
#define DELETE_HOLD_TICKS      45       /* ~1.5 s holding the X deletes every photo */
/* Bezel badges (voice_badge / role_badge in ui/main.json; keep in sync). */
#define VOICE_X0               364
#define VOICE_X1               420
#define VOICE_Y0               60
#define VOICE_Y1               116
#define ROLE_X0                404
#define ROLE_X1                460
#define ROLE_Y0                212
#define ROLE_Y1                268
/* Turn card (1.7.0), as placed in ui/main.json. */
#define CARD_X0                60
#define CARD_X1                420
#define CARD_Y0                133
#define CARD_Y1                347
#define CARD_TITLE_COLUMNS     22
#define CARD_TITLE_LINES       2
#define CARD_COLUMNS           26
#define CARD_LINES             4
/* Dice panel (ui/main.json "dice"; keep in sync): up to 5 per row. */
#define DIE_SIZE               64
#define DIE_GAP                12
#define DIE_ROW_MAX            5
#define DIE_ROW_Y_SINGLE       196
#define DIE_ROW_Y_TOP          162
#define DIE_ROW_Y_BOTTOM       236
#define DICE_ROLL_TICKS        24       /* ~0.8 s of tumbling numbers */
#define DICE_SHOW_TICKS        180      /* ~6 s with the result */
#define DIE_COLOR_NORMAL       0x1E2A33
#define DIE_COLOR_GOOD         0xB37800 /* gold: maximum or success */
#define DIE_COLOR_BAD          0xA0102A /* red: a 1 */
/* Dice request handoff: release/acquire on the device; the PC preview (MSVC)
 * runs GSP and the demo on one thread. */
#if defined(__GNUC__)
#define SEQ_LOAD(p)            __atomic_load_n((p), __ATOMIC_ACQUIRE)
#define SEQ_BUMP(p)            ((void)__atomic_add_fetch((p), 1U, __ATOMIC_RELEASE))
#else
#define SEQ_LOAD(p)            (*(volatile uint32_t *)(p))
#define SEQ_BUMP(p)            ((void)(++*(volatile uint32_t *)(p)))
#endif
/* Secret card text box: 332 px wide at 20 px, 11 lines of 24 px. */
#define SECRET_COLUMNS         27
#define SECRET_LINES           11
#define SECRET_CAPACITY        480

/* Blink phases in ticks (~100 ms close, ~33 ms hold, ~133 ms open), eased. */
#define BLINK_CLOSE_TICKS      3
#define BLINK_HOLD_TICKS       1
#define BLINK_OPEN_TICKS       4
#define BLINK_TOTAL_TICKS      (BLINK_CLOSE_TICKS + BLINK_HOLD_TICKS + BLINK_OPEN_TICKS)

/* Each blade piece moves in a straight line between its open and closed top-left corner.
 * Generated with the geometry of ui/main.json (keep in sync), set by set. */
typedef struct {
    esp_err_t (*set_position)(esp_gsp_handle_t gsp, int32_t x, int32_t y);
    int16_t open_x, open_y, closed_x, closed_y;
} shutter_piece_t;

static const shutter_piece_t SHUTTER[SHUTTER_SETS * SHUTTER_PIECES] = {
    { gsp_cogitador_s0_blade0_set_position, -50, -191, -50, 13 },
    { gsp_cogitador_s0_edge0_set_position, -50, 38, -50, 242 },
    { gsp_cogitador_s0_blade1_set_position, 253, -284, 76, -182 },
    { gsp_cogitador_s0_edge1_set_position, 267, -112, 90, -10 },
    { gsp_cogitador_s0_blade2_set_position, 253, 32, 76, -70 },
    { gsp_cogitador_s0_edge2_set_position, 267, 88, 90, -14 },
    { gsp_cogitador_s0_blade3_set_position, -50, 439, -50, 235 },
    { gsp_cogitador_s0_edge3_set_position, -50, 438, -50, 234 },
    { gsp_cogitador_s0_blade4_set_position, -293, 32, -116, -70 },
    { gsp_cogitador_s0_edge4_set_position, -80, 88, 97, -14 },
    { gsp_cogitador_s0_blade5_set_position, -293, -284, -116, -182 },
    { gsp_cogitador_s0_edge5_set_position, -107, 39, 11, 243 },
    { gsp_cogitador_s0_edge0b_set_position, -335, 37, -218, 242 },
    { gsp_cogitador_s1_blade0_set_position, -106, -236, -141, -35 },
    { gsp_cogitador_s1_edge0_set_position, -12, -9, -48, 192 },
    { gsp_cogitador_s1_blade1_set_position, 322, -255, 130, -185 },
    { gsp_cogitador_s1_edge1_set_position, 327, -102, 136, -33 },
    { gsp_cogitador_s1_blade2_set_position, 180, 105, 24, -26 },
    { gsp_cogitador_s1_edge2_set_position, 205, 145, 49, 14 },
    { gsp_cogitador_s1_blade3_set_position, -215, 385, -180, 184 },
    { gsp_cogitador_s1_edge3_set_position, -82, 385, -46, 184 },
    { gsp_cogitador_s1_blade4_set_position, -270, -40, -78, -110 },
    { gsp_cogitador_s1_edge4_set_position, -48, 34, 143, -35 },
    { gsp_cogitador_s1_blade5_set_position, -303, -299, -147, -168 },
    { gsp_cogitador_s1_edge5_set_position, -136, 22, -56, 243 },
    { gsp_cogitador_s1_edge0b_set_position, -293, -58, -213, 163 },
    { gsp_cogitador_s2_blade0_set_position, -40, -270, -110, -78 },
    { gsp_cogitador_s2_edge0_set_position, 34, -48, -35, 143 },
    { gsp_cogitador_s2_blade1_set_position, 385, -215, 184, -180 },
    { gsp_cogitador_s2_edge1_set_position, 385, -82, 184, -46 },
    { gsp_cogitador_s2_blade2_set_position, 105, 180, -26, 24 },
    { gsp_cogitador_s2_edge2_set_position, 145, 205, 14, 49 },
    { gsp_cogitador_s2_blade3_set_position, -255, 322, -185, 130 },
    { gsp_cogitador_s2_edge3_set_position, -102, 327, -33, 136 },
    { gsp_cogitador_s2_blade4_set_position, -236, -106, -35, -141 },
    { gsp_cogitador_s2_edge4_set_position, -9, -12, 192, -48 },
    { gsp_cogitador_s2_blade5_set_position, -299, -303, -168, -147 },
    { gsp_cogitador_s2_edge5_set_position, -154, 11, -113, 243 },
    { gsp_cogitador_s2_edge0b_set_position, -234, -146, -193, 86 },
    { gsp_cogitador_s3_blade0_set_position, 32, -293, -70, -116 },
    { gsp_cogitador_s3_edge0_set_position, 88, -80, -14, 97 },
    { gsp_cogitador_s3_blade1_set_position, 439, -50, 235, -50 },
    { gsp_cogitador_s3_edge1_set_position, 438, -50, 234, -50 },
    { gsp_cogitador_s3_blade2_set_position, 32, 253, -70, 76 },
    { gsp_cogitador_s3_edge2_set_position, 88, 267, -14, 90 },
    { gsp_cogitador_s3_blade3_set_position, -283, 253, -181, 76 },
    { gsp_cogitador_s3_edge3_set_position, -112, 267, -10, 90 },
    { gsp_cogitador_s3_blade4_set_position, -191, -50, 13, -50 },
    { gsp_cogitador_s3_edge4_set_position, 38, -50, 242, -50 },
    { gsp_cogitador_s3_blade5_set_position, -284, -293, -182, -116 },
    { gsp_cogitador_s3_edge5_set_position, -160, 8, -160, 243 },
    { gsp_cogitador_s3_edge0b_set_position, -160, -222, -160, 13 },
};

static esp_err_t shutter_set_visible(esp_gsp_handle_t ui, int set, bool visible)
{
    switch (set) {
    case 0: return gsp_cogitador_shutter0_set_visible(ui, visible);
    case 1: return gsp_cogitador_shutter1_set_visible(ui, visible);
    case 2: return gsp_cogitador_shutter2_set_visible(ui, visible);
    default: return gsp_cogitador_shutter3_set_visible(ui, visible);
    }
}

typedef struct {
    uint32_t color;         /* 0xRRGGBB */
    float gaze_range;       /* fraction of IRIS_MAX_OFFSET */
    uint16_t hold_min_ms;   /* gaze hold range */
    uint16_t hold_max_ms;
    float spring_hz;        /* gaze responsiveness */
    float pupil;            /* base pupil diameter, px */
} eye_style_t;

static const eye_style_t STYLES[APP_COGITADOR_EYE_STATE_COUNT] = {
    [APP_COGITADOR_EYE_IDLE]       = { 0x00E5FF, 1.00f, 700, 2800, 2.6f, 84.0f },
    [APP_COGITADOR_EYE_LISTENING]  = { 0xFF1A1A, 0.45f, 1200, 3200, 2.2f, 104.0f },
    [APP_COGITADOR_EYE_PROCESSING] = { 0xFFB000, 0.70f, 250, 700, 3.4f, 70.0f },
    [APP_COGITADOR_EYE_SPEAKING]   = { 0x20FF60, 0.30f, 900, 2400, 2.0f, 82.0f },
    [APP_COGITADOR_EYE_ERROR]      = { 0xB040FF, 0.85f, 1500, 4000, 1.2f, 60.0f },
};

/* Render-task state is touched only by the GSP timer/event callbacks.
 * requested_state is the single cross-task word: an aligned 32-bit store from
 * the application task and a load on the render task (no read-modify-write). */
struct app_cogitador_eye {
    esp_gsp_handle_t ui;
    app_cogitador_eye_config_t config;
    void *timer;
    volatile int32_t requested_state;
    volatile int32_t blink_request; /* set by any task, consumed by the timer */
    volatile int32_t gallery_open;  /* set by any task: pause the eye under the gallery */
    /* Long press on the gallery X (render task only: interceptor + timer). */
    uint32_t ticks;                 /* animation timer ticks, also while paused */
    bool x_held;
    bool x_fired;
    uint32_t x_since;
    /* Dice: the producer fills dice_req_* and then bumps dice_req_seq (release);
     * the render task copies them when it sees a new sequence (acquire). */
    app_cogitador_eye_roll_t dice_req;
    uint32_t dice_req_seq;
    uint32_t dice_seen_seq;         /* render task only from here on */
    app_cogitador_eye_roll_t dice;
    uint32_t dice_tick;
    bool dice_active;
    volatile int32_t secret_open;   /* set by any task, cleared on the render task */
    volatile int32_t role_mode;     /* set by any task: hold the eye to leave */
    volatile int32_t card_open;     /* turn card wanted: set by any task */
    bool card_visible;              /* render task: the card yields to dice/secret/gallery */
    /* Hold on the eye in role mode (render task only: interceptor + timer). */
    bool eye_held;
    bool eye_fired;
    uint32_t eye_since;
    app_cogitador_eye_state_t drawn_state;
    uint32_t rng;
    /* Gaze spring (offsets from centre, px). */
    float gx, gy, vx, vy, tx, ty;
    uint32_t hold_ticks;
    uint32_t micro_ticks;
    /* Pupil. */
    float pupil;
    /* Blink. */
    uint32_t blink_wait_ticks;
    uint32_t blink_tick;
    bool blinking;
    bool double_blink;
    /* Last values pushed to the scene, to avoid redundant setters. */
    int32_t last_iris_x, last_iris_y, last_pupil, last_lid;
    int shutter_set;                /* visible blink set, -1 when open */
    uint32_t last_glow, last_ring, last_core;
    uint32_t glow_ticks;   /* ticks since the last glow repaint */
    float phase;
    app_cogitador_eye_snapshot_t stats;
};

/* Record a setter error; returns true on success so callers cache only values
 * the scene accepted (a rejected setter is retried on the next tick). */
static bool remember(struct app_cogitador_eye *eye, esp_gsp_err_t err)
{
    if (err != ESP_GSP_OK) {
        eye->stats.last_error = err;
        return false;
    }
    return true;
}

static uint32_t rng_next(struct app_cogitador_eye *eye)
{
    uint32_t x = eye->rng;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    eye->rng = x;
    return x;
}

static float rng_unit(struct app_cogitador_eye *eye)
{
    return (float)(rng_next(eye) & 0xFFFFFF) / (float)0x1000000;
}

static uint32_t rng_range(struct app_cogitador_eye *eye, uint32_t lo, uint32_t hi)
{
    return lo + (hi > lo ? rng_next(eye) % (hi - lo + 1U) : 0U);
}

static uint32_t ms_to_ticks(uint32_t ms)
{
    return (ms + EYE_TICK_MS - 1U) / EYE_TICK_MS;
}

static uint32_t scale_rgb(uint32_t rgb, float k)
{
    if (k < 0.0f) {
        k = 0.0f;
    }
    if (k > 1.0f) {
        k = 1.0f;
    }
    const uint32_t r = (uint32_t)(((rgb >> 16) & 0xFF) * k);
    const uint32_t g = (uint32_t)(((rgb >> 8) & 0xFF) * k);
    const uint32_t b = (uint32_t)((rgb & 0xFF) * k);
    return (r << 16) | (g << 8) | b;
}

static uint32_t lighten_rgb(uint32_t rgb, float k)
{
    const uint32_t r = (rgb >> 16) & 0xFF;
    const uint32_t g = (rgb >> 8) & 0xFF;
    const uint32_t b = rgb & 0xFF;
    return ((r + (uint32_t)((255U - r) * k)) << 16) |
           ((g + (uint32_t)((255U - g) * k)) << 8) |
           (b + (uint32_t)((255U - b) * k));
}

static void pick_gaze_target(struct app_cogitador_eye *eye)
{
    const eye_style_t *style = &STYLES[eye->drawn_state];
    const float angle = rng_unit(eye) * 6.2831853f;
    /* sqrt gives a uniform distribution over the disc; bias slightly to centre. */
    float radius = sqrtf(rng_unit(eye)) * style->gaze_range * IRIS_MAX_OFFSET;
    if ((rng_next(eye) & 3U) == 0U) {
        radius *= 0.2f; /* occasional glance back to centre */
    }
    eye->tx = cosf(angle) * radius;
    eye->ty = sinf(angle) * radius * 0.8f; /* eyes travel less vertically */
    if (eye->drawn_state == APP_COGITADOR_EYE_PROCESSING) {
        eye->ty -= 18.0f; /* "thinking": glance upwards */
    }
    eye->hold_ticks = ms_to_ticks(rng_range(eye, style->hold_min_ms, style->hold_max_ms));
}

static void schedule_blink(struct app_cogitador_eye *eye)
{
    eye->blink_wait_ticks = ms_to_ticks(rng_range(eye, 2500, 7000));
}

static void apply_colors(struct app_cogitador_eye *eye, float glow_gain)
{
    const uint32_t base = STYLES[eye->drawn_state].color;
    /* The glow ring is a 400x400 px repaint. Quantize the pulse to 8 levels and at
     * most GLOW_MIN_TICKS apart: every panel transfer needs internal DMA bounce
     * buffers (the BSP disables PSRAM-direct DMA), so traffic must stay low. */
    const float quantized = (float)lroundf(glow_gain * GLOW_LEVELS) / GLOW_LEVELS;
    const uint32_t glow = scale_rgb(base, quantized);
    const bool state_changed = base != eye->last_ring;
    if (++eye->glow_ticks < GLOW_MIN_TICKS && !state_changed) {
        glow_gain = -1.0f; /* skip the glow this tick */
    }
    if (glow_gain >= 0.0f && glow != eye->last_glow &&
            remember(eye, gsp_cogitador_glow_set_color_rgb888(eye->ui, glow))) {
        eye->last_glow = glow;
        eye->glow_ticks = 0;
    }
    const uint32_t ring = base;
    const uint32_t core = lighten_rgb(base, 0.35f);
    if (ring != eye->last_ring && remember(eye, gsp_cogitador_iris_ring_set_color_rgb888(eye->ui, ring))) {
        eye->last_ring = ring;
    }
    if (core != eye->last_core && remember(eye, gsp_cogitador_iris_core_set_color_rgb888(eye->ui, core))) {
        eye->last_core = core;
    }
}

static float blink_closure(struct app_cogitador_eye *eye)
{
    if (!eye->blinking) {
        return 0.0f;
    }
    const uint32_t t = eye->blink_tick;
    float x;
    if (t < BLINK_CLOSE_TICKS) {
        x = (float)(t + 1U) / BLINK_CLOSE_TICKS;
    } else if (t < BLINK_CLOSE_TICKS + BLINK_HOLD_TICKS) {
        return 1.0f;
    } else {
        const uint32_t open = t - BLINK_CLOSE_TICKS - BLINK_HOLD_TICKS;
        x = 1.0f - (float)(open + 1U) / BLINK_OPEN_TICKS;
    }
    return x * x * (3.0f - 2.0f * x); /* smoothstep: soft start and landing */
}

static void step_blink(struct app_cogitador_eye *eye)
{
    if (eye->blinking) {
        if (++eye->blink_tick >= BLINK_TOTAL_TICKS) {
            eye->blinking = false;
            eye->stats.blinks++;
            if (eye->double_blink) {
                eye->double_blink = false;
                eye->blink_wait_ticks = 3;
            } else {
                schedule_blink(eye);
            }
        }
        return;
    }
    if (eye->blink_wait_ticks > 0U) {
        eye->blink_wait_ticks--;
        return;
    }
    eye->blinking = true;
    eye->blink_tick = 0;
    eye->double_blink = eye->double_blink || (rng_next(eye) % 5U) == 0U;
}

/* The generated setters are per object (die0..die9): dispatch on the index. */
#define DIE_CALL(i, suffix, ...)                                                            \
    do {                                                                                    \
        switch (i) {                                                                        \
        case 0: remember(eye, (esp_gsp_err_t)gsp_cogitador_die0##suffix(eye->ui, __VA_ARGS__)); break; \
        case 1: remember(eye, (esp_gsp_err_t)gsp_cogitador_die1##suffix(eye->ui, __VA_ARGS__)); break; \
        case 2: remember(eye, (esp_gsp_err_t)gsp_cogitador_die2##suffix(eye->ui, __VA_ARGS__)); break; \
        case 3: remember(eye, (esp_gsp_err_t)gsp_cogitador_die3##suffix(eye->ui, __VA_ARGS__)); break; \
        case 4: remember(eye, (esp_gsp_err_t)gsp_cogitador_die4##suffix(eye->ui, __VA_ARGS__)); break; \
        case 5: remember(eye, (esp_gsp_err_t)gsp_cogitador_die5##suffix(eye->ui, __VA_ARGS__)); break; \
        case 6: remember(eye, (esp_gsp_err_t)gsp_cogitador_die6##suffix(eye->ui, __VA_ARGS__)); break; \
        case 7: remember(eye, (esp_gsp_err_t)gsp_cogitador_die7##suffix(eye->ui, __VA_ARGS__)); break; \
        case 8: remember(eye, (esp_gsp_err_t)gsp_cogitador_die8##suffix(eye->ui, __VA_ARGS__)); break; \
        default: remember(eye, (esp_gsp_err_t)gsp_cogitador_die9##suffix(eye->ui, __VA_ARGS__)); break; \
        }                                                                                   \
    } while (0)

static void set_die_visible(struct app_cogitador_eye *eye, unsigned i, bool visible)
{
    DIE_CALL(i, _set_visible, visible);
}

static void set_die_position(struct app_cogitador_eye *eye, unsigned i, int32_t x, int32_t y)
{
    DIE_CALL(i, _slot_set_position, x, y);
}

static void set_die_color(struct app_cogitador_eye *eye, unsigned i, uint32_t rgb)
{
    DIE_CALL(i, _face_set_color_rgb888, rgb);
}

static void set_die_text(struct app_cogitador_eye *eye, unsigned i, const char *text)
{
    DIE_CALL(i, _value_set_text, text);
}

static void set_die_number(struct app_cogitador_eye *eye, unsigned i, unsigned value)
{
    char text[12];
    snprintf(text, sizeof(text), "%u", value);
    set_die_text(eye, i, text);
}

/* Up to DIE_ROW_MAX dice in one centred row; more in two (the top one gets the odd die). */
static void place_dice(struct app_cogitador_eye *eye, unsigned count)
{
    const unsigned top = count <= DIE_ROW_MAX ? count : (count + 1U) / 2U;
    for (unsigned i = 0; i < count; ++i) {
        const bool first_row = i < top;
        const unsigned in_row = first_row ? top : count - top;
        const unsigned col = first_row ? i : i - top;
        const int32_t width = (int32_t)in_row * DIE_SIZE + ((int32_t)in_row - 1) * DIE_GAP;
        const int32_t x = 240 - width / 2 + (int32_t)col * (DIE_SIZE + DIE_GAP);
        const int32_t y = count <= DIE_ROW_MAX ? DIE_ROW_Y_SINGLE
                          : (first_row ? DIE_ROW_Y_TOP : DIE_ROW_Y_BOTTOM);
        set_die_position(eye, i, x, y);
    }
}

static void hide_dice(struct app_cogitador_eye *eye)
{
    eye->dice_active = false;
    remember(eye, gsp_cogitador_dice_set_visible(eye->ui, false));
}

/* Render task: start a new roll, tumble, settle on the results, hide. */
static void step_dice(struct app_cogitador_eye *eye)
{
    const uint32_t seq = SEQ_LOAD(&eye->dice_req_seq);
    if (seq != eye->dice_seen_seq) {
        eye->dice_seen_seq = seq;
        eye->dice = eye->dice_req;
        remember(eye, (esp_gsp_err_t)gsp_cogitador_dice_title_set_text(eye->ui, eye->dice.title));
        remember(eye, (esp_gsp_err_t)gsp_cogitador_dice_total_set_text(eye->ui, " "));
        place_dice(eye, eye->dice.count);
        for (unsigned i = 0; i < APP_COGITADOR_EYE_MAX_DICE; ++i) {
            const bool used = i < eye->dice.count;
            if (used) {
                set_die_color(eye, i, DIE_COLOR_NORMAL);
            }
            set_die_visible(eye, i, used);
        }
        eye->dice_tick = 0;
        eye->dice_active = true;
        remember(eye, gsp_cogitador_dice_set_visible(eye->ui, true));
    }
    if (!eye->dice_active) {
        return;
    }
    eye->dice_tick++;
    if (eye->dice_tick < DICE_ROLL_TICKS) {
        if ((eye->dice_tick & 1U) == 0U) {
            for (unsigned i = 0; i < eye->dice.count; ++i) {
                set_die_number(eye, i, rng_range(eye, 1, eye->dice.tumble));
            }
        }
    } else if (eye->dice_tick == DICE_ROLL_TICKS) {
        for (unsigned i = 0; i < eye->dice.count; ++i) {
            const uint8_t mark = eye->dice.marks[i];
            set_die_text(eye, i, eye->dice.faces[i][0] ? eye->dice.faces[i] : "?");
            set_die_color(eye, i, mark == APP_COGITADOR_EYE_DIE_GOOD ? DIE_COLOR_GOOD
                                  : (mark == APP_COGITADOR_EYE_DIE_BAD ? DIE_COLOR_BAD
                                                                 : DIE_COLOR_NORMAL));
        }
        remember(eye, (esp_gsp_err_t)gsp_cogitador_dice_total_set_text(
                          eye->ui, eye->dice.result[0] ? eye->dice.result : " "));
    } else if (eye->dice_tick > DICE_ROLL_TICKS + DICE_SHOW_TICKS) {
        hide_dice(eye);
    }
}

static void animate(esp_gsp_handle_t ui, void *ctx)
{
    (void)ui;
    struct app_cogitador_eye *eye = ctx;
    eye->ticks++;
    if (eye->x_held && !eye->x_fired && eye->ticks - eye->x_since >= DELETE_HOLD_TICKS) {
        eye->x_fired = true; /* fire while still held; the release is swallowed */
        if (eye->config.on_gallery) {
            eye->config.on_gallery(APP_COGITADOR_GALLERY_DELETE_ALL, eye->config.gallery_ctx);
        }
    }
    if (eye->eye_held && !eye->eye_fired && eye->ticks - eye->eye_since >= DELETE_HOLD_TICKS) {
        eye->eye_fired = true; /* fire while still held; the release is swallowed */
        eye->blink_request = 1;
        if (eye->config.on_action) {
            eye->config.on_action(APP_COGITADOR_EYE_ACTION_CLOSE_HOLD, eye->config.action_ctx);
        }
    }
    step_dice(eye);
    /* The turn card is the last scene object (drawn on top): hide it while the
     * dice, a secret or the gallery are shown, and bring it back afterwards. */
    const bool card_wanted = eye->card_open && !eye->dice_active && !eye->secret_open &&
                             !eye->gallery_open;
    if (card_wanted != eye->card_visible &&
            remember(eye, gsp_cogitador_card_set_visible(eye->ui, card_wanted))) {
        eye->card_visible = card_wanted;
    }
    if (eye->gallery_open || eye->dice_active || eye->secret_open || eye->card_open) {
        return; /* covered by an overlay: no eye repaints, less DMA traffic */
    }
    eye->stats.frames++;

    int32_t requested = eye->requested_state;
    if (requested < 0 || requested >= APP_COGITADOR_EYE_STATE_COUNT) {
        requested = APP_COGITADOR_EYE_ERROR;
    }
    if ((app_cogitador_eye_state_t)requested != eye->drawn_state) {
        eye->drawn_state = (app_cogitador_eye_state_t)requested;
        eye->stats.state = eye->drawn_state;
        pick_gaze_target(eye);
    }
    const eye_style_t *style = &STYLES[eye->drawn_state];

    /* Gaze: critically damped spring towards the current target, plus microsaccades. */
    if (eye->hold_ticks > 0U) {
        eye->hold_ticks--;
    } else {
        pick_gaze_target(eye);
    }
    if (++eye->micro_ticks >= 9U) {
        eye->micro_ticks = 0;
        eye->tx += ((float)rng_range(eye, 0, 6) - 3.0f);
        eye->ty += ((float)rng_range(eye, 0, 4) - 2.0f);
    }
    const float w = 6.2831853f * style->spring_hz;
    eye->vx += (w * w * (eye->tx - eye->gx) - 2.0f * w * eye->vx) * EYE_DT;
    eye->vy += (w * w * (eye->ty - eye->gy) - 2.0f * w * eye->vy) * EYE_DT;
    eye->gx += eye->vx * EYE_DT;
    eye->gy += eye->vy * EYE_DT;
    const float r = sqrtf(eye->gx * eye->gx + eye->gy * eye->gy);
    if (r > IRIS_MAX_OFFSET) {
        eye->gx *= IRIS_MAX_OFFSET / r;
        eye->gy *= IRIS_MAX_OFFSET / r;
    }
    const int32_t ix = IRIS_HOME + (int32_t)lroundf(eye->gx);
    const int32_t iy = IRIS_HOME + (int32_t)lroundf(eye->gy);
    if ((ix != eye->last_iris_x || iy != eye->last_iris_y) &&
            remember(eye, gsp_cogitador_iris_set_position(eye->ui, ix, iy))) {
        eye->last_iris_x = ix;
        eye->last_iris_y = iy;
    }

    /* Pupil: per-state size, speaking pulses with the output level. */
    eye->phase += EYE_DT;
    float target = style->pupil;
    float glow_gain = 1.0f;
    if (eye->drawn_state == APP_COGITADOR_EYE_SPEAKING && eye->config.level) {
        const float level = (float)eye->config.level(eye->config.level_ctx) / 100.0f;
        target += level * 40.0f;
        glow_gain = 0.55f + 0.45f * level;
    } else if (eye->drawn_state == APP_COGITADOR_EYE_PROCESSING) {
        glow_gain = 0.6f + 0.4f * (0.5f + 0.5f * sinf(eye->phase * 9.0f));
    } else if (eye->drawn_state == APP_COGITADOR_EYE_LISTENING) {
        glow_gain = 0.8f + 0.2f * (0.5f + 0.5f * sinf(eye->phase * 3.0f));
    } else if (eye->drawn_state == APP_COGITADOR_EYE_ERROR) {
        glow_gain = (fmodf(eye->phase, 1.2f) < 0.6f) ? 1.0f : 0.35f;
    }
    eye->pupil += (target - eye->pupil) * 0.25f;
    int32_t pupil = (int32_t)lroundf(eye->pupil);
    pupil = pupil < PUPIL_MIN ? PUPIL_MIN : (pupil > PUPIL_MAX ? PUPIL_MAX : pupil);
    pupil &= ~1; /* even diameter keeps the pupil centred */
    if (pupil != eye->last_pupil) {
        bool ok = remember(eye, gsp_cogitador_pupil_set_w(eye->ui, pupil));
        ok = remember(eye, gsp_cogitador_pupil_set_h(eye->ui, pupil)) && ok;
        ok = remember(eye, gsp_cogitador_pupil_set_radius(eye->ui, pupil / 2)) && ok;
        ok = remember(eye, gsp_cogitador_pupil_set_position(eye->ui, IRIS_HALF - pupil / 2,
                                                      IRIS_HALF - pupil / 2)) && ok;
        if (ok) {
            eye->last_pupil = pupil;
        }
    }

    apply_colors(eye, glow_gain);

    /* Blink shutter. */
    if (eye->blink_request) {
        eye->blink_request = 0;
        if (!eye->blinking) {
            eye->blink_wait_ticks = 0;
        }
    }
    step_blink(eye);
    const float closure = blink_closure(eye);
    const int32_t step = (int32_t)lroundf(closure * 1000.0f);
    if (step != eye->last_lid) {
        /* Open: every set hidden. Otherwise the set that matches the closure (0..3). */
        int set = -1;
        if (step > 0) {
            set = (int)(closure * SHUTTER_SETS);
            set = set >= SHUTTER_SETS ? SHUTTER_SETS - 1 : set;
        }
        bool ok = true;
        if (set >= 0) {
            for (size_t i = 0; i < SHUTTER_PIECES; ++i) {
                const shutter_piece_t *piece = &SHUTTER[set * SHUTTER_PIECES + i];
                const int32_t x = piece->open_x +
                                  (int32_t)lroundf((piece->closed_x - piece->open_x) * closure);
                const int32_t y = piece->open_y +
                                  (int32_t)lroundf((piece->closed_y - piece->open_y) * closure);
                ok = remember(eye, piece->set_position(eye->ui, x, y)) && ok;
            }
            ok = remember(eye, shutter_set_visible(eye->ui, set, true)) && ok;
        }
        if (set != eye->shutter_set) {
            if (eye->shutter_set >= 0) {
                ok = remember(eye, shutter_set_visible(eye->ui, eye->shutter_set, false)) && ok;
            }
            eye->shutter_set = set;
        }
        if (ok) {
            eye->last_lid = step;
        }
    }
}

static bool gallery_event(struct app_cogitador_eye *eye, const esp_gsp_event_t *event)
{
    app_cogitador_gallery_action_t action;
    if (gsp_cogitador_event_is_photos_open(event)) {
        action = APP_COGITADOR_GALLERY_OPEN;
    } else if (gsp_cogitador_event_is_gallery_close(event)) {
        action = APP_COGITADOR_GALLERY_CLOSE;
    } else if (gsp_cogitador_event_is_gallery_prev(event)) {
        action = APP_COGITADOR_GALLERY_PREV;
    } else if (gsp_cogitador_event_is_gallery_next(event)) {
        action = APP_COGITADOR_GALLERY_NEXT;
    } else if (gsp_cogitador_event_is_gallery_touch(event)) {
        action = APP_COGITADOR_GALLERY_TOUCH;
    } else {
        return false;
    }
    if (eye->config.on_gallery) {
        eye->config.on_gallery(action, eye->config.gallery_ctx);
    }
    return true;
}

#if defined(ESP_PLATFORM) /* the PC sim_bridge has no input interceptor */
/* Raw touch samples (render task): track a press that starts on the gallery X.
 * GSP has no long-press event; a held X deletes all photos and its release
 * must not also close the gallery as a normal tap. */
static bool on_input(esp_gsp_handle_t ui, int32_t x, int32_t y, bool pressed, void *ctx)
{
    (void)ui;
    struct app_cogitador_eye *eye = ctx;
    /* Role mode: a press held on the eye (not on a bezel badge or an overlay)
     * leaves the game; a short tap still interrupts. */
    const bool on_badge = (x >= VOICE_X0 && x < VOICE_X1 && y >= VOICE_Y0 && y < VOICE_Y1) ||
                          (x >= ROLE_X0 && x < ROLE_X1 && y >= ROLE_Y0 && y < ROLE_Y1) ||
                          (eye->card_open && x >= CARD_X0 && x < CARD_X1 && y >= CARD_Y0 &&
                           y < CARD_Y1);
    const bool eye_free = eye->role_mode && !eye->gallery_open && !eye->dice_active &&
                          !eye->secret_open && !on_badge;
    if (pressed) {
        if (!eye->eye_held && eye_free) {
            eye->eye_held = true;
            eye->eye_fired = false;
            eye->eye_since = eye->ticks;
        } else if (eye->eye_held && !eye_free && !eye->eye_fired) {
            eye->eye_held = false;
        }
    } else if (eye->eye_held) {
        const bool fired = eye->eye_fired;
        eye->eye_held = false;
        eye->eye_fired = false;
        if (fired) {
            return true; /* the hold already acted: no tap on release */
        }
    }
    if (pressed && eye->eye_fired) {
        return true;
    }
    const bool on_x = x >= CLOSE_X0 && x < CLOSE_X1 && y >= CLOSE_Y0 && y < CLOSE_Y1;
    if (pressed) {
        if (!eye->x_held && eye->gallery_open && on_x) {
            eye->x_held = true;
            eye->x_fired = false;
            eye->x_since = eye->ticks;
        } else if (eye->x_held && !on_x && !eye->x_fired) {
            eye->x_held = false; /* slid off the X: neither delete nor block */
        }
        return eye->x_fired;
    }
    const bool swallow = eye->x_held && eye->x_fired;
    eye->x_held = false;
    eye->x_fired = false;
    return swallow;
}
#endif

/* Overlays and bezel buttons (1.6.0). Returns true when the event was consumed. */
static bool rol_event(struct app_cogitador_eye *eye, const esp_gsp_event_t *event)
{
    if (gsp_cogitador_event_is_dice_close(event)) {
        if (eye->dice_tick >= DICE_ROLL_TICKS) {
            hide_dice(eye); /* keep it while tumbling */
        }
        return true;
    }
    if (gsp_cogitador_event_is_secret_close(event)) {
        remember(eye, gsp_cogitador_secret_set_visible(eye->ui, false));
        eye->secret_open = 0;
        return true;
    }
    app_cogitador_eye_action_t action;
    if (gsp_cogitador_event_is_card_tap(event)) {
        if (!eye->card_open || !eye->card_visible) {
            return true;
        }
        /* Hide at once for feedback; the application hides it again (idempotent). */
        if (remember(eye, gsp_cogitador_card_set_visible(eye->ui, false))) {
            eye->card_visible = false;
        }
        eye->card_open = 0;
        eye->blink_request = 1;
        action = APP_COGITADOR_EYE_ACTION_CARD;
    } else if (gsp_cogitador_event_is_voice_next(event)) {
        action = APP_COGITADOR_EYE_ACTION_VOICE_NEXT;
    } else if (gsp_cogitador_event_is_role_roll(event)) {
        action = APP_COGITADOR_EYE_ACTION_ROLE_ROLL;
    } else {
        return false;
    }
    if (!eye->gallery_open && eye->config.on_action) {
        eye->config.on_action(action, eye->config.action_ctx);
    }
    return true;
}

static void on_event(esp_gsp_handle_t ui, const esp_gsp_event_t *event, void *ctx)
{
    (void)ui;
    struct app_cogitador_eye *eye = ctx;
    if (gallery_event(eye, event) || rol_event(eye, event)) {
        return;
    }
    if (!gsp_cogitador_event_is_eye_tap(event) || eye->gallery_open || eye->dice_active ||
            eye->secret_open) {
        return;
    }
    eye->stats.taps++;
    /* Acknowledge the touch with a quick blink. */
    if (!eye->blinking) {
        eye->blink_wait_ticks = 0;
    }
    if (eye->config.on_tap) {
        eye->config.on_tap(eye->config.tap_ctx);
    }
}

esp_gsp_err_t app_cogitador_eye_create(esp_gsp_handle_t ui, const app_cogitador_eye_config_t *config,
                                 app_cogitador_eye_handle_t *out_handle)
{
    if (!out_handle) {
        return ESP_GSP_ERR_INVALID_ARG;
    }
    *out_handle = NULL;
    if (!ui || !config) {
        return ESP_GSP_ERR_INVALID_ARG;
    }
    struct app_cogitador_eye *eye = calloc(1, sizeof(*eye));
    if (!eye) {
        return ESP_GSP_ERR_NO_MEM;
    }
    eye->ui = ui;
    eye->config = *config;
    eye->rng = config->seed ? config->seed : 0x5EED1234u;
    eye->requested_state = APP_COGITADOR_EYE_IDLE;
    eye->drawn_state = APP_COGITADOR_EYE_IDLE;
    eye->pupil = STYLES[APP_COGITADOR_EYE_IDLE].pupil;
    eye->last_iris_x = eye->last_iris_y = eye->last_pupil = eye->last_lid = -1000;
    eye->shutter_set = -1;
    eye->last_glow = eye->last_ring = eye->last_core = 0xFFFFFFFFu;
    pick_gaze_target(eye);
    schedule_blink(eye);

    remember(eye, esp_gsp_set_press_feedback_enabled(ui, false));
    remember(eye, (esp_gsp_err_t)gsp_cogitador_status_set_text(ui, " "));
    esp_gsp_err_t err = eye->stats.last_error;
    if (err == ESP_GSP_OK) {
        eye->timer = esp_gsp_timer_create(ui, EYE_TICK_MS, animate, eye);
        if (!eye->timer) {
            err = ESP_GSP_ERR_NO_MEM;
        }
    }
    if (err == ESP_GSP_OK) {
        /* Publish only a fully initialized context; dispatch may start now. */
        err = esp_gsp_on_event(ui, on_event, eye);
        if (err != ESP_GSP_OK) {
            (void)esp_gsp_timer_delete(ui, eye->timer);
        }
    }
    if (err == ESP_GSP_OK) {
#if defined(ESP_PLATFORM)
        /* Optional: without it the X only closes (no delete-all gesture). */
        (void)esp_gsp_set_input_interceptor(ui, on_input, eye);
#endif
    }
    if (err != ESP_GSP_OK) {
        free(eye);
        return err;
    }
    *out_handle = eye;
    return ESP_GSP_OK;
}

void app_cogitador_eye_set_state(app_cogitador_eye_handle_t handle, app_cogitador_eye_state_t state)
{
    if (handle && state >= APP_COGITADOR_EYE_IDLE && state < APP_COGITADOR_EYE_STATE_COUNT) {
        handle->requested_state = (int32_t)state;
    }
}

void app_cogitador_eye_blink(app_cogitador_eye_handle_t handle)
{
    if (handle) {
        handle->blink_request = 1;
    }
}

esp_gsp_err_t app_cogitador_eye_set_status(app_cogitador_eye_handle_t handle, const char *utf8)
{
    if (!handle) {
        return ESP_GSP_ERR_INVALID_ARG;
    }
    return (esp_gsp_err_t)gsp_cogitador_status_set_text(handle->ui,
                                                  (utf8 && utf8[0]) ? utf8 : " ");
}

esp_gsp_err_t app_cogitador_eye_set_photo_count(app_cogitador_eye_handle_t handle, unsigned count)
{
    if (!handle) {
        return ESP_GSP_ERR_INVALID_ARG;
    }
    char text[8];
    snprintf(text, sizeof(text), "%u", count > 99U ? 99U : count);
    esp_gsp_err_t err = (esp_gsp_err_t)gsp_cogitador_photo_count_set_text(handle->ui, text);
    const esp_gsp_err_t vis = (esp_gsp_err_t)gsp_cogitador_photo_badge_set_visible(handle->ui, count > 0U);
    return err != ESP_GSP_OK ? err : vis;
}

esp_gsp_err_t app_cogitador_eye_show_photo(app_cogitador_eye_handle_t handle, const uint8_t *jpeg, size_t size,
                                     unsigned position, unsigned count)
{
    if (!handle) {
        return ESP_GSP_ERR_INVALID_ARG;
    }
    esp_gsp_err_t err = ESP_GSP_OK;
    if (jpeg && size > 0) {
        /* The previous picture stays visible while this one decodes. */
        err = (esp_gsp_err_t)gsp_cogitador_gallery_photo_set_image(handle->ui, jpeg, size);
    }
    char text[16];
    snprintf(text, sizeof(text), "%u / %u", position, count);
    const esp_gsp_err_t idx = (esp_gsp_err_t)gsp_cogitador_gallery_index_set_text(handle->ui, text);
    handle->gallery_open = 1;
    const esp_gsp_err_t vis = (esp_gsp_err_t)gsp_cogitador_gallery_set_visible(handle->ui, true);
    return err != ESP_GSP_OK ? err : (idx != ESP_GSP_OK ? idx : vis);
}

esp_gsp_err_t app_cogitador_eye_hide_gallery(app_cogitador_eye_handle_t handle)
{
    if (!handle) {
        return ESP_GSP_ERR_INVALID_ARG;
    }
    const esp_gsp_err_t err = (esp_gsp_err_t)gsp_cogitador_gallery_set_visible(handle->ui, false);
    handle->gallery_open = 0;
    return err;
}

esp_gsp_err_t app_cogitador_eye_set_voice_initial(app_cogitador_eye_handle_t handle, char initial)
{
    if (!handle) {
        return ESP_GSP_ERR_INVALID_ARG;
    }
    if (initial >= 'a' && initial <= 'z') {
        initial = (char)(initial - 32);
    }
    const char text[2] = { (initial >= 'A' && initial <= 'Z') ? initial : 'V', '\0' };
    return (esp_gsp_err_t)gsp_cogitador_voice_badge_text_set_text(handle->ui, text);
}

esp_gsp_err_t app_cogitador_eye_set_role_mode(app_cogitador_eye_handle_t handle, bool enabled)
{
    if (!handle) {
        return ESP_GSP_ERR_INVALID_ARG;
    }
    handle->role_mode = enabled ? 1 : 0;
    return (esp_gsp_err_t)gsp_cogitador_role_badge_set_visible(handle->ui, enabled);
}

esp_gsp_err_t app_cogitador_eye_set_role_badge(app_cogitador_eye_handle_t handle, const char *text)
{
    if (!handle || !text || !text[0]) {
        return ESP_GSP_ERR_INVALID_ARG;
    }
    return (esp_gsp_err_t)gsp_cogitador_role_badge_text_set_text(handle->ui, text);
}

esp_gsp_err_t app_cogitador_eye_show_roll(app_cogitador_eye_handle_t handle, const app_cogitador_eye_roll_t *roll)
{
    if (!handle || !roll || roll->count == 0 || roll->count > APP_COGITADOR_EYE_MAX_DICE ||
            roll->tumble < 2 || roll->tumble > 100) {
        return ESP_GSP_ERR_INVALID_ARG;
    }
    handle->dice_req = *roll;
    /* Terminate the copied strings whatever the caller sent. */
    for (unsigned i = 0; i < APP_COGITADOR_EYE_MAX_DICE; ++i) {
        handle->dice_req.faces[i][sizeof(handle->dice_req.faces[i]) - 1] = '\0';
    }
    handle->dice_req.title[sizeof(handle->dice_req.title) - 1] = '\0';
    handle->dice_req.result[sizeof(handle->dice_req.result) - 1] = '\0';
    SEQ_BUMP(&handle->dice_req_seq);
    return ESP_GSP_OK;
}

esp_gsp_err_t app_cogitador_eye_show_secret(app_cogitador_eye_handle_t handle, const char *player,
                                      const char *text)
{
    if (!handle || !text) {
        return ESP_GSP_ERR_INVALID_ARG;
    }
    char clean[SECRET_CAPACITY];
    char wrapped[SECRET_CAPACITY];
    char name[40];
    char title[64];
    secret_text_sanitize(player, name, sizeof(name), true);
    snprintf(title, sizeof(title), "SOLO PARA %s", name[0] ? name : "TI");
    secret_text_sanitize(text, clean, sizeof(clean), false);
    secret_text_wrap(clean, SECRET_COLUMNS, SECRET_LINES, wrapped, sizeof(wrapped));
    esp_gsp_err_t err = (esp_gsp_err_t)gsp_cogitador_secret_title_set_text(handle->ui, title);
    const esp_gsp_err_t body = (esp_gsp_err_t)gsp_cogitador_secret_text_set_text(
        handle->ui, wrapped[0] ? wrapped : " ");
    handle->secret_open = 1;
    const esp_gsp_err_t vis = (esp_gsp_err_t)gsp_cogitador_secret_set_visible(handle->ui, true);
    return err != ESP_GSP_OK ? err : (body != ESP_GSP_OK ? body : vis);
}

esp_gsp_err_t app_cogitador_eye_show_card(app_cogitador_eye_handle_t handle, const char *title,
                                          const char *text, const char *hint)
{
    if (!handle) {
        return ESP_GSP_ERR_INVALID_ARG;
    }
    char clean[SECRET_CAPACITY];
    char head[(CARD_TITLE_COLUMNS * 2 + 1) * CARD_TITLE_LINES + 1]; /* accents: 2 bytes */
    char body[SECRET_CAPACITY];
    char foot[64];
    secret_text_sanitize(title ? title : "", clean, sizeof(clean), true);
    secret_text_wrap(clean, CARD_TITLE_COLUMNS, CARD_TITLE_LINES, head, sizeof(head));
    secret_text_sanitize(text ? text : "", clean, sizeof(clean), false);
    secret_text_wrap(clean, CARD_COLUMNS, CARD_LINES, body, sizeof(body));
    secret_text_sanitize(hint ? hint : "", clean, sizeof(clean), true);
    secret_text_wrap(clean, CARD_TITLE_COLUMNS + 6, 1, foot, sizeof(foot));
    esp_gsp_err_t err = (esp_gsp_err_t)gsp_cogitador_card_title_set_text(
        handle->ui, head[0] ? head : " ");
    const esp_gsp_err_t e2 = (esp_gsp_err_t)gsp_cogitador_card_text_set_text(
        handle->ui, body[0] ? body : " ");
    const esp_gsp_err_t e3 = (esp_gsp_err_t)gsp_cogitador_card_hint_set_text(
        handle->ui, foot[0] ? foot : " ");
    handle->card_open = 1; /* the render task shows it on its next tick */
    return err != ESP_GSP_OK ? err : (e2 != ESP_GSP_OK ? e2 : e3);
}

esp_gsp_err_t app_cogitador_eye_hide_card(app_cogitador_eye_handle_t handle)
{
    if (!handle) {
        return ESP_GSP_ERR_INVALID_ARG;
    }
    handle->card_open = 0; /* the render task hides it on its next tick */
    return ESP_GSP_OK;
}

esp_gsp_err_t app_cogitador_eye_read(app_cogitador_eye_handle_t handle, app_cogitador_eye_snapshot_t *out_snapshot)
{
    if (!handle || !out_snapshot) {
        return ESP_GSP_ERR_INVALID_ARG;
    }
    *out_snapshot = handle->stats;
    return ESP_GSP_OK;
}

esp_gsp_err_t app_cogitador_eye_destroy(app_cogitador_eye_handle_t *handle)
{
    if (!handle) {
        return ESP_GSP_ERR_INVALID_ARG;
    }
    struct app_cogitador_eye *eye = *handle;
    if (!eye) {
        return ESP_GSP_OK;
    }
#if defined(ESP_PLATFORM)
    (void)esp_gsp_set_input_interceptor(eye->ui, NULL, NULL);
#endif
    esp_gsp_err_t err = esp_gsp_on_event(eye->ui, NULL, NULL);
    if (err != ESP_GSP_OK) {
        return err;
    }
    if (eye->timer) {
        err = esp_gsp_timer_delete(eye->ui, eye->timer);
        if (err != ESP_GSP_OK) {
            return err;
        }
        eye->timer = NULL;
    }
    free(eye);
    *handle = NULL;
    return ESP_GSP_OK;
}
