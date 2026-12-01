# Implementation Plan: MG-523 External MIDI output

**Branch**: worktree branch (spec dir `523-mg-523-external-midi-output`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

The plan has three parts:

- **Core schedule (Qt-free)**: `midi::output::scheduleComposition` turns the song into time-ordered packed short messages: program change at 0, then controls and notes, with mute and solo respected and note-offs placed before note-ons at equal times. `safeResetMessages` builds the explicit safe reset.
- **Service layer**: a `MidiOutputPort` abstraction with two implementations, WinMM (`midiOutOpen`, `midiOutShortMsg`, `midiOutReset`, `midiOutClose`) and `MockMidiOutputPort`. `MidiOutputService` adds explicit choose and None, `play`, `stop`/`panic` (always the safe reset), a 2 ms precise timer pump against a replaceable monotonic clock, tracking of sounding notes, and loss handling.
- **Studio**: the MIDI devices dialog gains an output combo and status. The Transport menu gains "Play on e&xternal MIDI device" (`actionPlayExternal`) and "MIDI &panic (all notes off)" (`actionMidiPanic`). The in-app Stop also stops external playback, and in-app Play stops external playback first. Closing the studio sends a safe reset.

## Technical Context

**Language/Version**: C++20 MSVC /W4 /WX; Qt 6. WinMM output lives only in `src/qt`.

**Testing**:

- `tests/core_standalone/midi_output_check.cpp` (`core.midi_output_standalone`, every preset) covers:
  - schedule order and times at 120 BPM;
  - program change first;
  - mute and solo;
  - note-off before note-on at equal times;
  - starting from an offset;
  - safe reset layout: N note-offs, then 64 CC messages (64, 120, 121 and 123 on channels 0..15), checked with `static_assert` on `kResetControllersPerChannel == 4`.
- `tests/gui/test_midi_output.cpp` (RUN_SERIAL; it starts the studio; MOCK port and MOCK clock) covers:
  - nothing is opened at startup;
  - choose and None;
  - timing: at a mock time t, exactly the messages due at or before t have been sent, each stamped no earlier than its due time and no later than due + 2 ms when pumped every 2 ms;
  - mute;
  - the safe reset after each of the 6 stop paths (Stop, Panic, end of song, device change, studio close, restart);
  - panic while idle;
  - loss: playback stops and no further send attempts are made;
  - refusals (no output, nothing to play);
  - in-app Play stops external playback;
  - the song and history are unchanged;
  - dialog names, and the menu entries are listed;
  - API-ENUMERATION smoke test on the real WinMM output list (opens nothing).

## Constitution Check

- II: the schedule is pure core code.
- III: the device opens only on an explicit choice, with no silent switching.
- IV: MIDI correctness per S151, S603 and S604.
- V: the work is test-first.
- VI: MOCK timing is kept separate from ACTUAL device timing, which is owner-pending.
- Studio 2.0: external output never edits the song.

Result: pass.

## Project Structure

```text
include/midigenesis/midi/output_schedule.h, src/midi/output_schedule.cpp     (new, core)
include/midigenesis/qt/midi_devices.h, src/qt/midi_devices.cpp               (output port, mock, service)
src/gui/midi_devices_dialog.{h,cpp}                                           (output combo + status)
src/gui/mainwindow.{h,cpp}                                                    (service, actions, Stop/Play coupling, close)
tests/core_standalone/midi_output_check.cpp; tests/gui/test_midi_output.cpp; tests/CMakeLists.txt
docs/round3/ux/keyboard.md, capability-map.md, inventory; docs/round3/research/mg-523-external-midi-output.md
sources S603, S604 new; S602 and S151 reused
```
