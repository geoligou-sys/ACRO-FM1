#include "../firmware/src/mutate.h"
#include <assert.h>
#include <stdio.h>
typedef struct { unsigned on, off; } log_t;
static void sink(uint8_t voice, uint8_t note, uint8_t velocity, uint8_t on, void *user) {
    log_t *l = (log_t *)user; (void)voice; (void)note; (void)velocity;
    if (on) ++l->on; else ++l->off;
}
int main(void) {
    log_t l = {0,0}; mutate_voice_config_t a, b;
    mutate_init(sink, &l); mutate_get_voice(0, &a); mutate_get_voice(1, &b);
    assert(a.steps == 16 && a.enabled && b.steps == 16);
    a.steps = 8; a.pulses = 3; a.rotation = 2; a.mutation = 0; a.lock = 1;
    mutate_set_voice(0, &a); mutate_get_voice(0, &a); mutate_get_voice(1, &b);
    assert(a.steps == 8 && a.pulses == 3 && a.rotation == 2 && b.steps == 16);
    a.steps = 0; a.pulses = 255; a.gate = 0; mutate_set_voice(0, &a); mutate_get_voice(0, &a);
    assert(a.steps == 1 && a.pulses == 1 && a.gate == 1);
    mutate_set_tempo(100); mutate_start(); mutate_process(100u * 64u);
    assert(l.on > 0); mutate_stop(); assert(!mutate_running() && l.off > 0);
    mutate_reseed(12345u); puts("MUTATE core tests: PASS"); return 0;
}
