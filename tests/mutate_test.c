#include "../firmware/src/mutate.h"
#include <assert.h>
#include <stdio.h>
typedef struct { unsigned on, off; unsigned long clock; unsigned long hits[32]; unsigned hit_count; uint8_t event_note[256], event_on[256]; unsigned event_count; } log_t;
static void sink(uint8_t voice, uint8_t note, uint8_t velocity, uint8_t on, void *user) {
    log_t *l = (log_t *)user; (void)note; (void)velocity;
    if (voice != 0u) return;
    if (l->event_count < 256u) { l->event_note[l->event_count] = note; l->event_on[l->event_count++] = on; }
    if (on) {
        if (l->hit_count < 32u) l->hits[l->hit_count++] = l->clock;
        ++l->on;
    } else ++l->off;
}

static unsigned render_trace(uint32_t chunk, uint8_t *notes, uint8_t *ons) {
    log_t l = {0}; mutate_voice_config_t c, other;
    const uint32_t total = 12800u;
    mutate_init(sink, &l); mutate_get_voice(0, &c);
    c.steps = 7; c.pulses = 3; c.rotation = 2; c.mutation = 70; c.lock = 0;
    mutate_set_voice(0, &c);
    for (unsigned i = 1; i < MUTATE_VOICES; ++i) {
        mutate_get_voice((uint8_t)i, &other); other.enabled = 0;
        mutate_set_voice((uint8_t)i, &other);
    }
    mutate_set_tempo(100); mutate_reseed(0x12345678u); mutate_start();
    for (uint32_t done = 0; done < total;) {
        uint32_t n = total - done < chunk ? total - done : chunk;
        mutate_process(n); done += n;
    }
    mutate_stop();
    for (unsigned i = 0; i < l.event_count; ++i) {
        notes[i] = l.event_note[i]; ons[i] = l.event_on[i];
    }
    return l.event_count;
}

int main(void) {
    log_t l = {0}; mutate_voice_config_t a, b;
    mutate_init(sink, &l); mutate_get_voice(0, &a); mutate_get_voice(1, &b);
    assert(a.steps == 16 && a.enabled && b.steps == 16);
    a.steps = 8; a.pulses = 3; a.rotation = 2; a.mutation = 0; a.lock = 1;
    mutate_set_voice(0, &a); mutate_get_voice(0, &a); mutate_get_voice(1, &b);
    assert(a.steps == 8 && a.pulses == 3 && a.rotation == 2 && b.steps == 16);
    a.steps = 0; a.pulses = 255; a.gate = 0; mutate_set_voice(0, &a); mutate_get_voice(0, &a);
    assert(a.steps == 1 && a.pulses == 1 && a.gate == 1);

    /* A 4/16 pattern must begin at step 1 and distribute four hits evenly. */
    mutate_init(sink, &l);
    mutate_get_voice(0, &a);
    a.mutation = 0; a.lock = 1; a.pulses = 4; a.steps = 16; a.rotation = 0;
    mutate_set_voice(0, &a);
    for (unsigned i = 1; i < MUTATE_VOICES; ++i) {
        mutate_get_voice((uint8_t)i, &b); b.enabled = 0; mutate_set_voice((uint8_t)i, &b);
    }
    l.hit_count = l.on = l.off = 0; l.clock = 0;
    mutate_set_tempo(100); mutate_start();
    for (unsigned i = 0; i < 16; ++i) { l.clock += 100; mutate_process(100); }
    assert(l.hit_count == 4u);
    assert(l.hits[0] == 100u && l.hits[1] == 500u && l.hits[2] == 900u && l.hits[3] == 1300u);
    mutate_stop();
    assert(!mutate_running() && l.off > 0);

    /* Exhaustive Euclidean property: every rotation has exactly P pulses in N steps. */
    for (unsigned steps = 1; steps <= 32; ++steps) {
        for (unsigned pulses = 0; pulses <= steps; ++pulses) {
            for (unsigned rotation = 0; rotation < steps; ++rotation) {
                mutate_init(sink, &l);
                mutate_get_voice(0, &a);
                a.steps = (uint8_t)steps; a.pulses = (uint8_t)pulses;
                a.rotation = (uint8_t)rotation; a.mutation = 0; a.lock = 1;
                mutate_set_voice(0, &a);
                for (unsigned i = 1; i < MUTATE_VOICES; ++i) {
                    mutate_get_voice((uint8_t)i, &b); b.enabled = 0;
                    mutate_set_voice((uint8_t)i, &b);
                }
                l.hit_count = l.on = l.off = 0; l.clock = 0;
                mutate_set_tempo(1); mutate_start();
                for (unsigned i = 0; i < steps; ++i) {
                    l.clock = i + 1u;
                    mutate_process(1);
                }
                assert(l.on == pulses);
                if (pulses > 1u) {
                    unsigned min_gap = steps, max_gap = 0;
                    for (unsigned i = 0; i < pulses; ++i) {
                        unsigned next = i + 1u < pulses ? (unsigned)l.hits[i + 1u] : steps + (unsigned)l.hits[0];
                        unsigned gap = next - (unsigned)l.hits[i];
                        if (gap < min_gap) min_gap = gap;
                        if (gap > max_gap) max_gap = gap;
                    }
                    assert(max_gap - min_gap <= 1u);
                }
                mutate_stop();
            }
        }
    }

    /* Audio-block partitioning must not change the generated note event stream. */
    {
        uint8_t notes_a[256], ons_a[256], notes_b[256], ons_b[256], notes_c[256], ons_c[256];
        unsigned na = render_trace(12800u, notes_a, ons_a);
        unsigned nb = render_trace(127u, notes_b, ons_b);
        unsigned nc = render_trace(1u, notes_c, ons_c);
        assert(na == nb && nb == nc);
        for (unsigned i = 0; i < na; ++i)
            assert(notes_a[i] == notes_b[i] && ons_a[i] == ons_b[i] &&
                   notes_a[i] == notes_c[i] && ons_a[i] == ons_c[i]);
    }

    /* A tempo reduction must not leave the phase beyond the new step length. */
    mutate_init(sink, &l);
    mutate_get_voice(0, &a); a.steps = 4; a.pulses = 1; a.mutation = 0; a.lock = 1;
    mutate_set_voice(0, &a);
    for (unsigned i = 1; i < MUTATE_VOICES; ++i) {
        mutate_get_voice((uint8_t)i, &b); b.enabled = 0; mutate_set_voice((uint8_t)i, &b);
    }
    l.hit_count = l.on = l.off = 0; l.clock = 80;
    mutate_set_tempo(100); mutate_start(); mutate_process(80);
    mutate_set_tempo(50); l.clock = 100; mutate_process(20);
    assert(l.hit_count == 1u && l.hits[0] == 100u);
    mutate_stop();
    mutate_reseed(12345u); puts("MUTATE core tests: PASS"); return 0;
}
