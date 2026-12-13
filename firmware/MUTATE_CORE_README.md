# MUTATE for M-VAVE FM-1 — experimental integration

MUTATE is a four-voice generative sequencer prototype integrated into the Felucca-based FM-1 firmware branch.

## Included
- Four independent voice configurations in the generative core.
- Euclidean pulse placement (1–32 steps, 0–steps pulses, rotation).
- Per-voice mutation amount and LOCK in the core API.
- Deterministic xorshift/Turing-register variation and RESEED.
- Gate-based note release and explicit note-off before retrigger.
- Firmware audio-block scheduler bridge, currently clocked from the same 1/16 division as ACRO's standalone clock.
- Dedicated `NOTE_SRC_MUTATE` ownership, separate from keyboard, ARP, sequencer and ACRO notes.
- A sixth MENU tab, MUTATE, with a volatile RUN ON/OFF control. The engine defaults OFF.

## Still incomplete
- On-device menu controls for selecting a voice and editing its STEPS, PULSES, ROTATION, MUTATION and LOCK values.
- Persistent settings (current RUN state is volatile and defaults OFF).
- Full target firmware build and complete host regression suite.
- Target CPU/timing budget, browser emulator verification and physical FM-1 verification.

## Host test
```sh
cc -std=c99 -Wall -Wextra -Werror -pedantic firmware/src/mutate.c tests/mutate_test.c -o test_mutate
./test_mutate
```

This is an experimental development branch, not a flashable release. Do not install it on an FM-1 yet.
