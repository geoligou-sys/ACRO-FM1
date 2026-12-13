# MUTATE for M-VAVE FM-1 — experimental integration

MUTATE is a four-voice generative sequencer integrated into the Felucca-based FM-1 development branch.

## Included
- Four independent voices.
- Euclidean pulse placement (1–32 steps, 0–steps pulses, rotation), with the first hit anchored to step 1; exhaustive host checks cover every step/pulse/rotation combination and verify even circular spacing.
- Gate timing runs independently of the sequencer phase; tempo changes keep the phase within the new step length.
- Generated note events are invariant to audio callback block size (checked with single-sample, irregular and full-pattern blocks).
- Per-voice MUTATION (0–100%), STEPS, PULSES, ROTATION and LOCK.
- VOICE selector (1–4) and RESEED action.
- Deterministic xorshift/Turing-register variation.
- Gate-based note release and explicit note-off before retrigger.
- Firmware audio-block scheduler bridge, clocked from the same 1/16 division as ACRO's standalone clock.
- Dedicated `NOTE_SRC_MUTATE` ownership, separate from keyboard, ARP, sequencer and ACRO notes.
- A sixth MENU tab, shown as **MUT**, with RUN, VOICE, MUTATION, STEPS, PULSES, ROTATION, LOCK and RESEED.

## Limitations
- All MUTATE settings are currently volatile; they reset to defaults after power-off.
- No full target firmware build or complete host regression suite has been run for this integration.
- Target CPU/timing budget, browser emulator verification and physical FM-1 verification remain outstanding.

## Host core test
```sh
cc -std=c99 -Wall -Wextra -Werror -pedantic firmware/src/mutate.c tests/mutate_test.c -o test_mutate
./test_mutate
```

This is an experimental development branch, not a flashable release. Do not install it on an FM-1 yet.
