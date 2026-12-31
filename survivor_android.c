// The two things Blood 0.0.28's Android host does not provide: a durable save
// directory and audio output. Everything else is in Blood.
#ifdef __ANDROID__
#include <aaudio/AAudio.h>
#include <android/log.h>
#include <android/native_activity.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "ui_host_abi.h"

#pragma comment(lib, "android")
#pragma comment(lib, "log")
#pragma comment(lib, "aaudio")

// Blood 0.0.28's Android host omits three functions its shared UI layer references.
// Same "not supported" answer as Blood's headless desktop stubs.
__attribute__((weak)) uint64_t blood_ui_gpu_fence(uint64_t host, uint64_t token) {
    (void)host; (void)token; return 0;
}
__attribute__((weak)) uint64_t blood_ui_set_ime_cursor(uint64_t host, const UiImeCursor *cursor, uint64_t len) {
    (void)host; (void)cursor; (void)len; return 0;
}
__attribute__((weak)) uint64_t blood_ui_set_overlay_hits(uint64_t host, const ClipRect *rects, uint64_t len, uint64_t blocking) {
    (void)host; (void)rects; (void)len; (void)blocking; return 0;
}

enum { CUES = 3, VOICES = 8 };
static int16_t *cue_data[CUES];
static int32_t cue_frames[CUES];
// Each voice is owned by the game thread while cue < 0 and by the audio thread otherwise.
static atomic_int voice_cue[VOICES];
static int32_t voice_pos[VOICES];
static AAudioStream *stream;
static atomic_bool stream_lost;

static aaudio_data_callback_result_t mix(AAudioStream *s, void *user, void *out, int32_t frames) {
    (void)s; (void)user;
    int16_t *dst = out;
    memset(dst, 0, (size_t)frames * sizeof(int16_t));
    for (int v = 0; v < VOICES; v++) {
        int cue = atomic_load_explicit(&voice_cue[v], memory_order_acquire) - 1;
        if (cue < 0) continue;
        int32_t pos = voice_pos[v];
        for (int32_t i = 0; i < frames && pos < cue_frames[cue]; i++, pos++) {
            int32_t sum = dst[i] + cue_data[cue][pos];
            dst[i] = sum > 32767 ? 32767 : sum < -32768 ? -32768 : (int16_t)sum;
        }
        voice_pos[v] = pos;
        if (pos >= cue_frames[cue]) atomic_store_explicit(&voice_cue[v], 0, memory_order_release);
    }
    return AAUDIO_CALLBACK_RESULT_CONTINUE;
}

static void lost(AAudioStream *s, void *user, aaudio_result_t error) {
    (void)s; (void)user; (void)error;
    atomic_store(&stream_lost, true);
}

static void open_stream(void) {
    AAudioStreamBuilder *b = NULL;
    if (AAudio_createStreamBuilder(&b) != AAUDIO_OK) return;
    AAudioStreamBuilder_setSampleRate(b, 22050);
    AAudioStreamBuilder_setChannelCount(b, 1);
    AAudioStreamBuilder_setFormat(b, AAUDIO_FORMAT_PCM_I16);
    AAudioStreamBuilder_setPerformanceMode(b, AAUDIO_PERFORMANCE_MODE_LOW_LATENCY);
    AAudioStreamBuilder_setDataCallback(b, mix, NULL);
    AAudioStreamBuilder_setErrorCallback(b, lost, NULL);
    if (AAudioStreamBuilder_openStream(b, &stream) != AAUDIO_OK) stream = NULL;
    AAudioStreamBuilder_delete(b);
    if (stream) AAudioStream_requestStart(stream);
}

// Cues are loaded once, before the first play.
void survivor_audio_load(uint32_t cue, const uint8_t *pcm, size_t bytes) {
    if (cue >= CUES || cue_data[cue]) return;
    int16_t *copy = malloc(bytes);
    if (!copy) return;
    memcpy(copy, pcm, bytes);
    cue_frames[cue] = (int32_t)(bytes / 2);
    cue_data[cue] = copy;
}

void survivor_audio_play(uint32_t cue) {
    if (cue >= CUES || !cue_data[cue]) return;
    if (atomic_exchange(&stream_lost, false) && stream) {
        AAudioStream_close(stream);
        stream = NULL;
    }
    if (!stream) open_stream();
    for (int v = 0; v < VOICES; v++) {
        if (atomic_load_explicit(&voice_cue[v], memory_order_acquire) == 0) {
            voice_pos[v] = 0;
            atomic_store_explicit(&voice_cue[v], (int)cue + 1, memory_order_release);
            return;
        }
    }
}

// Stops the audio device while the app is in the background.
void survivor_audio_stop(void) {
    if (!stream) return;
    AAudioStream_close(stream);
    stream = NULL;
    for (int v = 0; v < VOICES; v++) atomic_store(&voice_cue[v], 0);
}
#else
typedef int survivor_android_unused;
#endif
