# MUTATE for M-VAVE FM-1 — core prototype v0.1

This is a host-testable generative core, deliberately isolated from the existing ACRO runtime. It is not a flashable firmware build.

## Included
- Four independent voice configurations.
- Euclidean pulse placement (1–32 steps, 0–steps pulses, rotation).
- Per-voice mutation amount and LOCK.
- Deterministic xorshift/Turing-register variation and RESEED.
- Gate-based note release and explicit note-off before retrigger.
- Callback interface intended for a dedicated firmware MIDI note source.

## Not yet integrated
- FM-1 menu/UI and persistent settings.
- Felucca source-aware MIDI ownership (NOTE_SRC_MUTATE).
- Actual scheduler tempo/division mapping and target audio-block integration.
- Firmware-target build, CPU/timing measurement, emulator and physical-device verification.

## Host test
```sh
cc -std=c99 -Wall -Wextra -Werror -pedantic firmware/src/mutate.c tests/mutate_test.c -o test_mutate
./test_mutate
```

The default step length (22,050 samples) is a placeholder for host tests only. Firmware integration must set it from the real transport clock. Do not flash this prototype.
