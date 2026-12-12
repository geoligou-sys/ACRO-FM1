# ACRO standalone audio path

## Status

Standalone ACRO passed its first full automated validation milestone on
2026-11-08 (branch commit `d42a5c1`). Both the standard device build and the
USB-host build completed; the complete host, UI, audio and regression suite
passed; and both installable packages were produced. Target image and RAM
figures were recorded for both variants. The browser emulator was skipped
because the CI runner did not have Emscripten (`emcc`), and no physical FM-1 /
OP-Z hardware test has been performed. This remains a prototype, not a
flash-approved release.

## What the current code actually does

The ACRO scheduler in `firmware/src/seq.c` now compiles independently of
`FELUCCA_USB_HOST`. Generated notes always use the FM-1's source-owned
internal voice path. The optional MIDI mirror is compiled only with USB-host
support and sends notes only when the selected destination is BOTH (or the
legacy USB MODE > ACRO path is selected).

There is an important distinction: the normal pattern sequencer still
plays through the FM-1's internal synth engines, independently of ACRO. The
new AUDIO > ACRO mode adds a separately generated phrase to those same
source-owned voices. While ACRO is active, melodic pattern notes are bypassed
for playback but remain intact in the saved pattern; drum tracks continue as
usual. This corrects the earlier shorthand that the current ACRO mode was
entirely silent on the FM-1.

## Internal synth interface and ownership

The engine-facing note functions in `voice.c` identify notes by track and
pitch, not by source. The prototype wraps them with a per-track, per-pitch
source mask: INPUT, ARP, SEQ, and ACRO each claim/release their own ownership
bit. The raw voice is started for the first claim and released only after the
final claim ends. This addresses the same-pitch cross-source note-off hazard
without changing the engine submodule's `voice_t` ABI.

This ownership layer is implemented but not yet fully regression-tested.
Broader tests are still required for MONO, LEGATO, UNISON, POLY, glide, engine
switching, sustain, and panic interactions.

## Required architecture

1. **Implemented in the prototype:** the phrase builder and timing state
   compile in ordinary USB-device builds as well as USB-host builds.
2. Keep one phrase/event representation for both destinations:
   - internal track audio: source-owned note start/release on the selected
     track's engine;
   - optional USB MIDI: the same note event on the track's assigned OP-Z
     channel when host mode is active.
3. **Partially implemented:** AUDIO > ACRO selects OFF, FM-1, or BOTH.
   The internal path requires no USB hardware. MIDI mirroring in BOTH still
   requires USB-host support and a connected powered USB host path.
4. **Implemented, not yet fully regression-tested:** generated notes have
   independent ownership; an ACRO note-off does not terminate keyboard,
   MIDI-input, or normal sequencer notes.
5. Keep voice allocation and engine note calls in the existing audio ISR
   context. Do not allocate memory or perform file/UI work from the ISR.
6. **Partially implemented:** stop, mode changes, panic, engine-switch requests,
   and USB link changes release ACRO-owned notes. Stop resumes the standalone
   clock on a fresh chord. Preset-load interactions still need explicit review.
7. Preserve existing projects, presets, and patterns. Generated progressions
   should live in separate per-track state and must not overwrite the user's
   saved step data.

## Musical generation

The phrase builder uses the track scale to build a diatonic triad, selects
an inversion by minimizing movement from the previous chord, adds in-scale
passing notes at a fixed 20% probability, and applies a fixed 12% note-gate
rest probability. Four eight-chord progression families supply roots
independently of pattern notes: I–V–vi–IV, I–vi–IV–V, I–IV–V–I, and
vi–IV–I–V. `REGEN` advances the deterministic generation counter and rotates
to the next family. `ACRO BEATS` selects 1, 2, 4, or 8 beats per chord; changing
the duration restarts the phrase without rotating the progression family.
Direct family selection and controls for octave range, passing-note
probability, and note-gate probability remain outstanding.

The next musical layer should add direct family selection and user controls for octave range, passing-note probability, and note-gate probability, without changing project/preset storage.

## Static resource estimate (not a build measurement)

The new source-owner mask is 4 tracks × 128 MIDI pitches = 512 bytes of
static RAM. The standalone scheduler state adds approximately 49 bytes
(mode/request flags, chord positions, counters, clocks, per-track PRNG state,
and generation counter), for about 561 bytes of additional static RAM before
alignment. The four progression tables occupy 32 bytes of read-only data.
This estimate does not include compiler-generated padding, stack use, or
additional code size. Only the target linker's symbol map can establish the
actual RAM and image-size impact.

The ACRO phrase builder and scheduler run from the audio event path. Their
worst-case target instruction cost has not been measured; the existing target
budget and host CPU tests do not yet establish an ACRO-specific worst case.

## Validation gates before flashing

- Build both configurations: ordinary firmware (USB host disabled) and the
  opt-in USB-host build.
- Run existing host/unit tests and add tests for ACRO phrase timing, source
  ownership, same-pitch overlaps, MONO/POLY behavior, stop/panic cleanup, and
  mode switching.
- Check target code size, RAM, and worst-case audio ISR budget.
- Verify standalone sound from the FM-1 outputs with no OP-Z connected.
- Verify USB-MIDI OUT to OP-Z separately, using a powered hub/adapter as
  required by the USB-host hardware design.

No firmware should be flashed as a release until these gates pass.


## Source ownership and remaining regression work

The implementation uses a per-track, per-pitch source mask in `voice.c`.
INPUT, ARP, SEQ, and ACRO each own an independent bit. The engine-facing
voice starts on the first claim and receives note-off when the final claim is
released. This avoids changing the Felucca-Engines `voice_t` ABI.

The host tests added so far cover all six source pairs, both release orders,
repeated claims, panic cleanup, progression roots, independent-clock timing,
and regeneration. They have **not been executed**. Broader regression work
is still needed for MONO/LEGATO/UNISON, sustain, TIE/SLIDE/RATCH, ARP HOLD,
engine-switch overlap, and preset-load interactions.

## Standalone generator prototype added

The ACRO scheduler and its note lifecycle now compile outside the
`FELUCCA_USB_HOST` conditional. The AUDIO menu has an `ACRO` row with `OFF`, `FM-1`, and a momentary
`REGEN` action, plus a separate `ACRO BEATS` row (1, 2, 4, or 8 beats per
chord). USB-host builds also expose `BOTH`; selecting it requests USB host
mode automatically, and a powered hub/adapter is still required by the FM-1
hardware. The generated phrase always uses the FM-1 internal synth voices;
`BOTH` additionally mirrors notes to USB MIDI. These settings are volatile
and are not stored in project/preset data. ACRO defaults to OFF and one beat
per chord after power-on.

In ACRO mode, each track generates an eight-chord diatonic cycle from its
`ROOT` and `SCALE` settings. The four cycles are I–V–vi–IV, I–vi–IV–V, I–IV–V–I, and vi–IV–I–V.
`REGEN` rotates to the next family. Each chord uses the selected 1/2/4/8-beat
duration; changing that setting restarts the current family. While PLAY is running it advances on each track's
sequencer clock, even when the current pattern step is empty or a TIE/REST.
While PLAY is stopped it runs from its own tempo-derived 16th-note clock. It
therefore needs neither user-entered pattern notes nor the sequencer transport.
Progression state is RAM-only and does not overwrite saved patterns or projects.

This is the first autonomous/internal-audio milestone, not the finished
Acrostic-style instrument. Per-track deterministic random streams are seeded from track index, ROOT,
SCALE, and a generation counter at PLAY/mode start; `REGEN` advances that
counter and restarts the progression without touching project data. AUDIO >
`ACRO BEATS` now selects 1, 2, 4, or 8 beats per chord; changing it restarts
the phrase cleanly. Direct family selection and user controls for gate/passing-note probability and octave range are still outstanding. The four diatonic progression families are selected by the generation counter; REGEN rotates them. Direct family selection and user controls for octave range, passing-note probability, and note-gate probability remain outstanding.

## Implemented on the OP-Z prototype branch

The firmware now has a per-track, per-pitch source mask in `voice.c`, outside
the Felucca-Engines `voice_t` structure. The mask distinguishes live input,
ARP, pattern sequencer, and ACRO. Sequencer call sites use the source-aware
note-on/off wrappers; the underlying voice is started only for the first
owner and released only after the final owner lets go. Track panic clears the
ownership map. The engine submodule's ABI and saved project/preset layouts are
not changed.

The legacy USB-host ACRO path still supports pattern-rooted phrases. The new
AUDIO > ACRO mode is separate: it generates its own diatonic progression and
plays internally without USB-host support. In BOTH mode, the same generated
notes are mirrored to the OP-Z when the USB host is active.

The tests in `tests/midi_control_test.c` cover all six pairs among `INPUT`,
`ARP`, `SEQ`, and `ACRO`, both release orders, repeated claims by one source,
panic cleanup, scale-valid roots across all four progression families,
eight-chord cycling from the independent clock while PLAY is stopped at
one- and two-beat chord lengths, duration changes without family rotation,
seed advancement, and progression-family rotation on REGEN. The UI tests also
check the two AUDIO rows and the four chord-duration choices. These tests
passed in the 2026-11-08 validation run. Engine-switch overlap and broader
MONO/LEGATO/UNISON, sustain, TIE/SLIDE/RATCH, ARP HOLD, and preset-load
interactions still need focused physical-device verification. The browser
emulator was not built because Emscripten was unavailable on the CI runner.
