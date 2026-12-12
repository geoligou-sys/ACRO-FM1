# OP-Z USB MIDI output (prototype)

This prototype adds an opt-in USB MIDI Host mode to the FM-1 firmware. It is a MIDI sequencer/output only: it does not record audio, capture samples or play sample loops.

## Build

Build with:

```sh
FELUCCA_USB_HOST=1 ./build.sh
```

The default build remains computer-facing USB device mode. The host option is not saved: every boot starts in device mode. It is entered only after an explicit menu choice (USB MODE > PATTERN/ACRO or AUDIO > ACRO > BOTH).

## Connect

The FM-1 USB PHY does not provide 5 V VBUS. Connect the FM-1 and OP-Z through an externally powered USB hub or a powered USB adapter. Do not rely on the FM-1 to power the OP-Z.

On the FM-1, open MENU > SYSTEM > USB MODE. Choose PATTERN for normal sequencer MIDI output or ACRO for the chord arpeggiator. Choose DEVICE to return the port to its normal computer-facing role.

While HOST is active, the same USB port cannot provide the computer-facing MIDI/audio connection, CDC console, editor or firmware update path. The host mode is deliberately opt-in and is never entered automatically at boot; choosing one of the explicit host menu modes requests it.

## Initial OP-Z channel map

The four FM-1 synth sequencer tracks send notes on these USB MIDI channels:

| FM-1 track | OP-Z synth track | MIDI channel |
| --- | --- | --- |
| 1 | BASS | 5 |
| 2 | LEAD | 6 |
| 3 | ARP | 7 |
| 4 | CHORD | 8 |

Configure the OP-Z tracks to receive on those channels if its current MIDI routing differs. Live FM-1 keyboard notes use the same 5–8 mapping while HOST is active.

USB MODE has three volatile choices:

- DEVICE: the normal computer-facing USB role (the default after every boot).
- PATTERN: send the four existing sequencer patterns as MIDI note-on/note-off events.
- ACRO: the legacy pattern-rooted host generator. It treats each played sequencer step's first note as a chord root, builds a diatonic triad from that track's ROOT/SCALE, chooses the closest inversion to the previous chord (voice leading), then plays its notes across equal subdivisions of the step. An eight-step pattern can describe an eight-chord progression; the track's DIV sets the chord duration.

There is also the newer standalone generator under AUDIO > ACRO. It does not need pattern notes or PLAY: choose FM-1 to hear its generated phrases through the internal synth engines, or BOTH to hear them internally and mirror the same notes over USB MIDI. BOTH automatically requests USB host mode; AUDIO > ACRO BEATS selects 1, 2, 4, or 8 beats per chord. REGEN rotates among four diatonic progression families and regenerates the phrase. This standalone generator is volatile and does not overwrite saved patterns or projects. It is available in non-host builds as FM-1 only; BOTH requires the USB-host build.

Both USB HOST modes use the channel map above and clear sustain/all-notes-off state on a newly enumerated connection. MIDI input from the host-connected device is ignored so the OP-Z remains a destination rather than feeding notes or clock back into the FM-1.

## Validation status

GitHub Actions run #21 (2026-12-11, commit `ee2ef4b`) completed successfully. The standard FM-1 build, the USB-host build, the complete host/UI/audio/regression suite, and the Emscripten browser emulator all built successfully. The emulator's native-versus-WASM audio comparison passed. The validation artifact contains both install packages (`fm1-device.fwsc` and `fm1-usb-host.fwsc`) and diagnostic binaries.

The host-side persistence tests accept the reported 1 MiB JEDEC IDs `0x856014` and `0xB36014`, and reject unknown IDs. The update-loader simulation verifies package integrity before erasing, writes only the application area, preserves the flash head and user-data region, and verifies the written app. A static review of the pinned flash driver's standard SPI commands against the [UC25HQ80 datasheet](https://www.ucuntech.com/uploads/20220324/d8602ea203b2303c2162d067ce715c4c.pdf) found the required WREN, status-read, fast-read, 4 KiB sector-erase and page-program commands in the part's command set. This is a command-set compatibility review, not a destructive write/readback test on the user's physical chip.

The firmware has not been tested on a physical FM-1 / OP-Z pair. In particular, actual flash erase/program/readback on the `0xB36014` device, the powered-hub connection, OP-Z endpoint enumeration, sustained MIDI traffic and audio interrupt headroom still require hardware validation. The prototype is therefore not yet cleared for installation on the user's device.
