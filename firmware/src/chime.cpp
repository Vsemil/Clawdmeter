#include "chime.h"
#include <Arduino.h>
#include "hal/console.h"
#include "ESP_I2S.h"
#include "es8311.h"
#include <string.h>
#include <esp_heap_caps.h>
#include <soc/soc_caps.h>
#include "ding.h"
#include "melody.h"

// Shared chime engine. See chime.h. Every board with sound shares one copy of
// the codec setup (ES8311 boards) and the non-blocking playback task.
//
// The ding and every alert melody are rendered once, at full level, into
// mono buffers and only streamed after that, scaled to the current gain on
// the way out: computing a sound live starved the DMA (ESP_I2S keeps
// I2S_DMA_FRAMES of buffers, ~33 ms at 44.1 kHz, and doesn't let us grow
// them) and crackled, and rendering a melody when its alert came froze the
// screen for seconds. The render runs in a background task started on the
// first chime_tick(), after setup() has made its own allocations, on core 0
// just above idle, so boot and the UI never wait for it. A ding asked for
// during its render plays when it finishes; a melody asked for before its
// own is ready plays the ding instead.
//
// The buffer lives in PSRAM where there is some. Without PSRAM (the C6) it
// takes internal RAM only while CHIME_RAM_RESERVE stays free, and a ding that
// doesn't fit is cut short with a fade. Live synthesis is left as a last
// resort for chips with an FPU; without one (the C6) it can't keep up, so a
// ding with no buffer is skipped and logged.
//
// A board with no amp-enable line (amp_enable null) keeps the codec's DAC
// muted between dings instead, so its always-on amp doesn't hiss. With
// codec_first (chime.h) the DAC is muted between dings on a switched amp too,
// so the amp never powers up or down into a live signal. A board with no
// codec (es8311_addr 0, a plain I2S amp) scales the samples by its volume
// instead; with no amp_enable either, its amp stays on and the I2S driver's
// auto-clear feeds it silence between dings.

// Share of the ding's own level (it peaks just under full scale): headroom
// for the codec and the small amp. ChimeConfig.volume sets the loudness.
#define DING_GAIN 0.7f
#define CHUNK_FRAMES 512
// ESP_I2S's DMA queue (6 descriptors of 240 frames): ~130 ms at 11025 Hz.
#define I2S_DMA_FRAMES (6 * 240)
// Above the Arduino loop (LVGL); on core 1 where there is one, away from the
// NimBLE host and radio on core 0.
#define CHIME_TASK_PRIORITY 10
#define CHIME_TASK_CORE (portNUM_PROCESSORS > 1 ? 1 : 0)
// Internal RAM left free when the buffer can't go to PSRAM.
#define CHIME_RAM_RESERVE (48 * 1024)
// A buffer shorter than this isn't worth it.
#define CHIME_MIN_S 0.5f
// Fade over the end of a ding cut short.
#define CHIME_FADE_S 0.03f

static I2SClass      i2s;
static ChimeConfig   cfg;
static bool          ready   = false;
static volatile bool playing = false;
static es8311_handle_t es    = nullptr;

static float    gain       = DING_GAIN;
static float    sample_vol = 1.0f;      // volume applied to the samples (no codec only)
static volatile uint8_t level_pct = 100;   // chime_set_level: device volume × quiet hours
// The gain everything plays at: the tuned one, scaled by the level.
static float eff_gain(void) { return gain * sample_vol * (float)level_pct / 100.0f; }
static int16_t* pcm        = nullptr;   // mono samples of the ding, at full level
static uint32_t pcm_frames = 0;         // how many fit (may be < ding_frames)
static volatile bool render_started = false;
static volatile bool rendering = false;  // the background render is running
static volatile bool pending   = false;  // play when the render finishes
static portMUX_TYPE  state_lock = portMUX_INITIALIZER_UNLOCKED;  // rendering, pending, playing

// Alert melodies: one PSRAM buffer each, at full level, rendered after the
// ding. None without PSRAM: the ding stands in.
static int16_t* volatile mel_pcm[MELODY_COUNT] = {};   // set once its render is done
static uint32_t mel_len[MELODY_COUNT] = {};

static bool es8311_setup(void) {
    es = es8311_create(0, cfg.es8311_addr);   // I2C port 0 (shared Wire bus)
    if (!es) return false;
    // mclk_inverted, sclk_inverted, mclk_from_mclk_pin, mclk_frequency, sample_frequency
    const es8311_clock_config_t clk = {
        false, false, true, cfg.sample_rate * 256, cfg.sample_rate
    };
    if (es8311_init(es, &clk, ES8311_RESOLUTION_16, ES8311_RESOLUTION_16) != ESP_OK) return false;
    es8311_sample_frequency_config(es, clk.mclk_frequency, clk.sample_frequency);
    es8311_microphone_config(es, false);
    es8311_voice_volume_set(es, cfg.volume, NULL);
    if (!cfg.amp_enable || cfg.codec_first) es8311_voice_mute(es, true);   // until a ding plays
    return true;
}

static bool start_i2s(void) {
    i2s.setPins(cfg.bclk, cfg.ws, cfg.dout, cfg.din, cfg.mclk);
    if (i2s.begin(I2S_MODE_STD, cfg.sample_rate, I2S_DATA_BIT_WIDTH_16BIT,
                  I2S_SLOT_MODE_STEREO, I2S_STD_SLOT_BOTH)) return true;
    device_console().println("chime: I2S init failed");
    return false;
}

// idle_off boards: the I2S driver's power-management lock blocks light sleep
// while it runs, and the codec inputs must not float once the pins let go.
static void i2s_park(void) {
    i2s.end();
    const int pins[] = { cfg.mclk, cfg.bclk, cfg.ws, cfg.dout };
    for (int p : pins) {
        if (p < 0) continue;
        pinMode(p, OUTPUT);
        digitalWrite(p, LOW);
    }
}

static int16_t chunk[CHUNK_FRAMES * 2];      // stereo frames, off the task stack

// Find room for the buffer: PSRAM, else internal RAM above the reserve
// (possibly fewer frames than the whole ding). Sets pcm / pcm_frames.
static bool allocate(void) {
    const uint32_t rate = (uint32_t)cfg.sample_rate, want = ding_frames(rate);
    pcm = (int16_t*)heap_caps_malloc((size_t)want * sizeof(int16_t), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (pcm) {
        pcm_frames = want;
        return true;
    }
    const size_t block = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    const size_t room = block > CHIME_RAM_RESERVE ? (block - CHIME_RAM_RESERVE) / sizeof(int16_t) : 0;
    const uint32_t frames = room < want ? (uint32_t)room : want;
    device_console().printf("chime: largest internal block %u bytes, room for %u of %u frames\n",
                  (unsigned)block, (unsigned)frames, (unsigned)want);
    if (frames < (uint32_t)(CHIME_MIN_S * rate)) return false;
    pcm = (int16_t*)heap_caps_malloc((size_t)frames * sizeof(int16_t), MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    if (!pcm) return false;
    pcm_frames = frames;
    return true;
}

// Render the ding at full level into `pcm`. False when there's no room.
static bool render(void) {
    if (!allocate()) return false;
    const uint32_t rate = (uint32_t)cfg.sample_rate, full = ding_frames(rate), frames = pcm_frames;
    const uint32_t fade = frames < full ? (uint32_t)(CHIME_FADE_S * rate) : 0;
    const uint32_t t0 = millis();
    for (uint32_t n = 0; n < frames; n++) {
        float s = (float)ding_sample_style(n, rate, 1.0f, (DingStyle)cfg.style);
        if (n + fade >= frames) s *= (float)(frames - n) / (float)(fade + 1);
        pcm[n] = (int16_t)s;
        if ((n & 2047) == 2047) vTaskDelay(1);  // let the idle task (and its watchdog) run
    }
    device_console().printf("chime: rendered %u frames at %d Hz in %lu ms (at %lu ms since boot)\n",
                  (unsigned)frames, cfg.sample_rate, (unsigned long)(millis() - t0),
                  (unsigned long)millis());
    return true;
}

// Render every alert melody at full level, each into its own PSRAM buffer.
static void render_melodies(void) {
    const uint32_t rate = (uint32_t)cfg.sample_rate, t0 = millis();
    for (int m = 0; m < MELODY_COUNT; m++) {
        if (m == MELODY_DING) continue;
        const uint32_t frames = melody_frames((Melody)m, rate);
        int16_t* buf = (int16_t*)heap_caps_malloc((size_t)frames * sizeof(int16_t), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
        if (!buf) break;                        // no PSRAM (or none left): the ding stands in
        for (uint32_t n = 0; n < frames; n++) {
            buf[n] = melody_sample((Melody)m, n, rate, 1.0f);
            if ((n & 2047) == 2047) vTaskDelay(1);
        }
        mel_len[m] = frames;
        mel_pcm[m] = buf;
    }
    device_console().printf("chime: rendered the melodies in %lu ms (at %lu ms since boot)\n",
                  (unsigned long)(millis() - t0), (unsigned long)millis());
}

static void start_playback(uint8_t m = MELODY_DING);

static void render_task(void* arg) {
    if (!render()) device_console().println("chime: no room to pre-render the ding");
    portENTER_CRITICAL(&state_lock);
    rendering = false;
    const bool play = pending;
    pending = false;
    portEXIT_CRITICAL(&state_lock);
    if (play) start_playback();
    render_melodies();
    vTaskDelete(nullptr);
}

// Stream `frames` mono samples from `buf` (full level) as stereo frames, at
// the current gain.
static void stream_mono(const int16_t* buf, uint32_t frames) {
    const int32_t q = (int32_t)lrintf(eff_gain() * 32768.0f);   // Q15, <= 1.0
    for (uint32_t n = 0; n < frames;) {
        uint32_t k = 0;
        for (; k < CHUNK_FRAMES && n < frames; k++, n++) {
            const int16_t v = (int16_t)(((int32_t)buf[n] * q) >> 15);
            chunk[2 * k] = v;
            chunk[2 * k + 1] = v;
        }
        i2s.write((uint8_t*)chunk, k * 2 * sizeof(int16_t));
    }
}

// Compute and stream the ding as it plays (no buffer; FPU chips only).
static void stream_live(void) {
    const uint32_t rate = (uint32_t)cfg.sample_rate, frames = ding_frames(rate);
    for (uint32_t n = 0; n < frames;) {
        uint32_t k = 0;
        for (; k < CHUNK_FRAMES && n < frames; k++, n++) {
            const int16_t s = ding_sample_style(n, rate, eff_gain(), (DingStyle)cfg.style);
            chunk[2 * k] = s;
            chunk[2 * k + 1] = s;
        }
        i2s.write((uint8_t*)chunk, k * 2 * sizeof(int16_t));
    }
}

// Amp on (or, without an amp line, the DAC unmuted) only while a ding plays.
// With codec_first both are switched: amp up before the DAC unmutes, DAC
// muted before the amp goes down.
static void output_on(bool on) {
    if (!cfg.codec_first) {
        if (cfg.amp_enable) cfg.amp_enable(on);
        else if (es) es8311_voice_mute(es, !on);
        return;
    }
    if (on) {
        if (cfg.amp_enable) {
            cfg.amp_enable(true);
            delay(2);  // let the amp leave shutdown before unmuting
        }
        if (es) es8311_voice_mute(es, false);
    } else {
        if (es) es8311_voice_mute(es, true);
        if (cfg.amp_enable) {
            if (es) delay(2);  // let the muted output settle before the amp goes off
            cfg.amp_enable(false);
        }
    }
}

// Play one sound (`arg`: a Melody; MELODY_DING is the ding, the others
// their rendered buffers).
static void chime_task(void* arg) {
    // Never renders here: this runs above the loop. render_task does it.
    const uint8_t m = (uint8_t)(uintptr_t)arg;
    const int16_t* buf = m == MELODY_DING ? pcm : mel_pcm[m];
    const uint32_t frames = m == MELODY_DING ? pcm_frames : mel_len[m];
    const bool buffered = buf != nullptr;
#if !SOC_CPU_HAS_FPU
    if (!buffered) {
        device_console().println("chime: no ding buffer (not enough internal RAM), skipped");
        playing = false;
        vTaskDelete(nullptr);
    }
#endif
    if (cfg.idle_off && !start_i2s()) {
        device_console().println("chime: I2S restart failed, ding skipped");
        playing = false;
        vTaskDelete(nullptr);
    }
    output_on(true);
    delay(8);                                  // let the amp settle (avoids turn-on pop)
    if (buffered) stream_mono(buf, frames);
#if SOC_CPU_HAS_FPU
    else stream_live();
#endif
    memset(chunk, 0, sizeof(chunk));           // a little silence, then let the
    i2s.write((uint8_t*)chunk, sizeof(chunk)); // whole DMA queue play out
    delay(I2S_DMA_FRAMES * 1000 / cfg.sample_rate + 5);
    output_on(false);
    if (cfg.idle_off) i2s_park();
    playing = false;
    vTaskDelete(nullptr);
}

static void start_playback(uint8_t m) {
    portENTER_CRITICAL(&state_lock);
    const bool busy = playing;
    playing = true;
    portEXIT_CRITICAL(&state_lock);
    if (busy) return;
    if (xTaskCreatePinnedToCore(chime_task, "chime", 4096, (void*)(uintptr_t)m, CHIME_TASK_PRIORITY, nullptr,
                                CHIME_TASK_CORE) != pdPASS)
        playing = false;   // couldn't spawn — stay silent rather than wedge the flag
}

static bool setup_codec(void) {
    if (cfg.es8311_addr == 0) {
        sample_vol = (cfg.volume > 100 ? 100 : cfg.volume) / 100.0f;
        return true;
    }
    if (es8311_setup()) return true;
    device_console().println("chime: ES8311 init failed");
    return false;
}

bool chime_init(const ChimeConfig& c) {
    cfg = c;
    if (cfg.amp_enable) cfg.amp_enable(false);   // amp off until we play

    // codec_first: the codec is set up before I2S starts its MCLK. Rewriting
    // its clock tree while MCLK runs made it NACK about one boot in three on
    // the LCD-3.5-C (ESP_ERR_INVALID_STATE in es8311_clock_config), leaving
    // the board silent. Writing its registers without MCLK worked there.
    const bool ok = cfg.codec_first ? setup_codec() && start_i2s()
                                    : start_i2s() && setup_codec();
    // Also after a failed init: a running I2S would block light sleep for good.
    if (cfg.idle_off) i2s_park();
    if (!ok) return false;
    ready = true;
    // No boot ding: the device may start at night, before the app has said
    // how loud to be (quiet hours, `vo`).
    device_console().println(es ? "chime: ES8311 ready" : "chime: I2S amp ready (no codec)");
    return true;
}

void chime_play(void) {
    if (!ready) return;
    portENTER_CRITICAL(&state_lock);
    const bool wait = !render_started || rendering;
    if (wait) pending = true;
    portEXIT_CRITICAL(&state_lock);
    if (!wait) start_playback();
}

void chime_play_melody(uint8_t melody) {
    if (melody >= MELODY_COUNT || melody == MELODY_DING || !mel_pcm[melody]) { chime_play(); return; }   // the ding stands in
    if (ready) start_playback(melody);
}

void chime_set_level(uint8_t pct) {
    level_pct = pct > 100 ? 100 : pct;
}

// Run render_task in the background on core 0 (the loop is on core 1) just
// above idle, so the BLE host keeps the CPU. The caller has set `rendering`.
static void start_render(void) {
    if (xTaskCreatePinnedToCore(render_task, "chime-render", 4096, nullptr, tskIDLE_PRIORITY + 1, nullptr, 0) != pdPASS) {
        portENTER_CRITICAL(&state_lock);
        rendering = false;   // play what there is (or nothing) instead
        const bool play = pending;
        pending = false;
        portEXIT_CRITICAL(&state_lock);
        if (play) start_playback();
    }
}

void chime_tick(void) {
    // First tick: setup() is done, so render now.
    if (!ready || render_started) return;
    portENTER_CRITICAL(&state_lock);
    render_started = true;
    rendering = true;
    portEXIT_CRITICAL(&state_lock);
    start_render();
}

void chime_tune(float g, int volume) {
    if (!ready || playing) return;
    gain = !(g >= 0.0f) ? 0.0f : (g > 1.0f ? 1.0f : g);   // NaN too; applied as it streams
    if (volume >= 0) {
        const int v = volume > 100 ? 100 : volume;
        if (es) es8311_voice_volume_set(es, v, NULL);
        else    sample_vol = v / 100.0f;
    }
    chime_play();   // the gain applies as it streams: nothing renders again
}
