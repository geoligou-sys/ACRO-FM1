#ifndef MUTATE_H
#define MUTATE_H
#include <stdint.h>
#define MUTATE_VOICES 4u
typedef struct {
    uint8_t steps, pulses, rotation, mutation, lock, note, velocity, gate, enabled;
} mutate_voice_config_t;
typedef void (*mutate_note_fn)(uint8_t voice, uint8_t note, uint8_t velocity, uint8_t on, void *user);
void mutate_init(mutate_note_fn emit, void *user);
void mutate_start(void);
void mutate_stop(void);
uint8_t mutate_running(void);
void mutate_set_tempo(uint32_t step_samples);
void mutate_set_voice(uint8_t voice, const mutate_voice_config_t *config);
void mutate_get_voice(uint8_t voice, mutate_voice_config_t *config);
void mutate_reseed(uint32_t seed);
void mutate_process(uint32_t samples);
#endif
