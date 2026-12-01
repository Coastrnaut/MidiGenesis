# Research: MG-523 External MIDI output

Sources:
- New: S603 (midiOutShortMsg) and S604 (midiOutReset).
- Reused: S602 (Windows MIDI Services and WinMM) and S151 (MIDI 1.0 channel mode messages).

The notes are in docs/round3/research/mg-523-external-midi-output.md.

## D1: The application schedules, WinMM sends

- **Decision**: each due message is sent with `midiOutShortMsg` from a precise 2 ms GUI-thread timer that reads a monotonic clock.
- **Rationale**: S603 describes a synchronous send without timestamps, so the timing has to come from the caller. A clock the tests can replace makes timing testable with the mock (MOCK timing).
- **Alternatives**: `midiStream*` buffered output was deferred: it is harder to stop instantly and to observe in tests. The Windows MIDI Services scheduler was not available (S602).

## D2: The safe reset is explicit, with the native reset as a backstop

- **Decision**: the reset sends these messages in order:
  1. A note-off for every sounding note.
  2. On each of the 16 channels: CC 64 = 0, CC 120, CC 121 and CC 123.
  3. `midiOutReset`.
- **Rationale**:
  - S151 defines All Sound Off (120), Reset All Controllers (121) and All Notes Off (123).
  - S604 says `midiOutReset` sends note-offs on every channel and turns sustain off.
  - The explicit messages can be observed on the mock port.
  - Explicit note-offs also cover devices that ignore the channel mode messages.
- **Alternative**: `midiOutReset` alone, rejected because the mock cannot observe it and it leaves controllers set.

## D3: Single sound source

- **Decision**: in-app Play stops external playback, and Play external stops the in-app transport. Stop stops both.
- **Rationale**: this follows the MG-512 rule of one source of sound at a time, so no doubled audio.

## D4: Loss

- **Decision**: a send that fails with an invalid handle or no driver counts as a lost device. Playback stops, the port closes, and the state becomes Lost. No other device is opened.
