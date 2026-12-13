#include "mutate.h"
#include <string.h>
typedef struct {
    mutate_voice_config_t cfg;
    uint32_t turing, rng, phase, gate_left;
    uint8_t note_on, current_note, step;
} voice_state_t;
static voice_state_t v[MUTATE_VOICES];
static mutate_note_fn emit_note;
static void *emit_user;
static uint32_t step_len = 22050u;
static uint8_t running;
static uint32_t xorshift32(uint32_t *s) {
    uint32_t x = *s ? *s : 0x6D2B79F5u;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5; *s = x; return x;
}
static uint8_t clamp8(uint32_t x, uint32_t lo, uint32_t hi) {
    return (uint8_t)(x < lo ? lo : x > hi ? hi : x);
}
static uint8_t euclidean_hit(uint8_t step, uint8_t steps, uint8_t pulses, uint8_t rotation) {
    uint8_t p = (uint8_t)((step + steps - (rotation % steps)) % steps);
    if (!pulses) return 0;
    return (uint8_t)((((uint16_t)p * pulses) % steps) < pulses);
}
static void note_off(uint8_t i) {
    if (v[i].note_on) {
        if (emit_note) emit_note(i, v[i].current_note, 0, 0, emit_user);
        v[i].note_on = 0; v[i].gate_left = 0;
    }
}
static __attribute__((noinline)) void mutate_step(uint8_t i) {
    voice_state_t *s = &v[i];
    uint8_t hit, note;
    uint32_t r, feedback;
    int32_t candidate;
    if (!s->cfg.enabled || !running) { note_off(i); return; }
    r = xorshift32(&s->rng);
    feedback = ((s->turing >> 31) ^ (s->turing >> 21) ^ (s->turing >> 1) ^ s->turing) & 1u;
    if (!s->cfg.lock && (r % 100u) < s->cfg.mutation) feedback ^= 1u;
    s->turing = (s->turing << 1) | feedback;
    hit = euclidean_hit(s->step, s->cfg.steps, s->cfg.pulses, s->cfg.rotation);
    if (hit && ((s->turing & 1u) || s->cfg.mutation < 50u)) {
        note = s->cfg.note;
        if (!s->cfg.lock && (r % 100u) < (s->cfg.mutation / 3u)) {
            candidate = (int32_t)note + (int32_t)((r >> 8) % 11u) - 5;
            note = (uint8_t)(candidate < 0 ? 0 : candidate > 127 ? 127 : candidate);
        }
        note_off(i);
        s->current_note = note; s->note_on = 1;
        s->gate_left = (step_len * s->cfg.gate) / 100u;
        if (!s->gate_left) s->gate_left = 1;
        if (emit_note) emit_note(i, note, s->cfg.velocity, 1, emit_user);
    } else note_off(i);
    s->step = (uint8_t)((s->step + 1u) % s->cfg.steps);
}
void mutate_init(mutate_note_fn emit, void *user) {
    uint8_t i;
    memset(v, 0, sizeof v); emit_note = emit; emit_user = user; running = 0; step_len = 22050u;
    for (i = 0; i < MUTATE_VOICES; ++i) {
        v[i].cfg.steps = 16; v[i].cfg.pulses = (uint8_t)(4u + i);
        v[i].cfg.mutation = 10; v[i].cfg.note = (uint8_t)(48u + i * 7u);
        v[i].cfg.velocity = 100; v[i].cfg.gate = 55; v[i].cfg.enabled = 1;
        v[i].rng = 0x9E3779B9u ^ ((uint32_t)i * 0x85EBCA6Bu);
        v[i].turing = 0xA5A5A5A5u ^ ((uint32_t)i * 0x27D4EB2Du);
    }
}
void mutate_start(void) {
    uint8_t i; running = 1;
    for (i = 0; i < MUTATE_VOICES; ++i) { v[i].phase = 0; v[i].step = 0; }
}
void mutate_stop(void) {
    uint8_t i; running = 0;
    for (i = 0; i < MUTATE_VOICES; ++i) note_off(i);
}
uint8_t mutate_running(void) { return running; }
void mutate_set_tempo(uint32_t samples) {
    uint8_t i;
    uint32_t next = samples ? samples : 1u;
    if (next != step_len) {
        for (i = 0; i < MUTATE_VOICES; ++i)
            v[i].phase %= next;
        step_len = next;
    }
}
void mutate_set_voice(uint8_t voice, const mutate_voice_config_t *config) {
    mutate_voice_config_t c;
    if (voice >= MUTATE_VOICES || !config) return;
    c = *config; c.steps = clamp8(c.steps, 1, 32); c.pulses = clamp8(c.pulses, 0, c.steps);
    c.rotation = (uint8_t)(c.rotation % c.steps); c.mutation = clamp8(c.mutation, 0, 100);
    c.note = clamp8(c.note, 0, 127); c.velocity = clamp8(c.velocity, 1, 127);
    c.gate = clamp8(c.gate, 1, 95); c.enabled = c.enabled ? 1u : 0u;
    v[voice].cfg = c; v[voice].step %= c.steps;
    if (!c.enabled) note_off(voice);
}
void mutate_get_voice(uint8_t voice, mutate_voice_config_t *config) {
    if (voice < MUTATE_VOICES && config) *config = v[voice].cfg;
}
void mutate_reseed(uint32_t seed) {
    uint8_t i; uint32_t x = seed ? seed : 0xC001D00Du;
    for (i = 0; i < MUTATE_VOICES; ++i) {
        v[i].rng = xorshift32(&x) ^ (0x9E3779B9u * (i + 1u));
        if (!v[i].rng) v[i].rng = 0x6D2B79F5u + i;
        v[i].turing = xorshift32(&x); v[i].step = 0;
    }
}
__attribute__((noinline)) void mutate_process(uint32_t samples) {
    uint8_t i;
    if (!running || !step_len) return;
    for (i = 0; i < MUTATE_VOICES; ++i) {
        voice_state_t *s = &v[i];
        uint32_t remain = samples;
        if (!s->cfg.enabled) { note_off(i); continue; }
        while (remain) {
            uint32_t to_step = step_len - s->phase;
            uint32_t n = remain < to_step ? remain : to_step;
            if (s->note_on && s->gate_left < n)
                n = s->gate_left;
            s->phase += n;
            remain -= n;
            if (s->note_on) {
                s->gate_left -= n;
                if (!s->gate_left)
                    note_off(i);
            }
            if (s->phase >= step_len) {
                s->phase = 0;
                mutate_step(i);
            }
        }
    }
}
