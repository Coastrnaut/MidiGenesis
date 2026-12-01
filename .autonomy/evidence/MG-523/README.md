# MG-523 External MIDI output: evidence

Worktree agent run on 2026-11-30, on top of MG-522 (ceeb33e). The native interface is WinMM output (`midiOutOpen`, `midiOutShortMsg`, `midiOutReset`, `midiOutClose`). It is the same choice MG-521 made for input; see that feature's research note.

## Evidence classes (kept separate)

| Class | What | Result |
|---|---|---|
| MOCK (timing) | `test_midi_output` drives `MockMidiOutputPort` with a MOCK clock. The service is pumped every 2 ms of mock time. | Every scheduled message went out in order. None was sent before its due time, and none more than 2 ms after it. |
| MOCK (behaviour) | Explicit choice, the safe reset on every stop path, device loss, refusals, one sound source, song unchanged, naming. | 5/5 behaviour slots passed (the timing slot is counted in the row above) |
| API-ENUMERATION | `winmmOutputEnumerationSmoke` lists the real WinMM output devices without opening any. | On this machine WinMM reported 1 MIDI output device. Nothing was opened or sent. This is not device evidence. |
| ACTUAL | Playing to a hardware synthesizer or loopback port, stopping in the middle of a note, unplugging during playback, and listening for stuck notes. | **Owner-pending: not performed** |

## Logs

- `red-phase-build.log`: the new tests did not compile before the implementation (C1083: `midigenesis/midi/output_schedule.h` missing).
- `ctest-release-targeted.log`: the targeted Release suite, 91/91 passed. It covers:
  - the midi core checks;
  - the MIDI input, recording and output suites;
  - key audition, edit, transport, the keyboard map, naming, focus and the studio;
  - every `ux.*`, `governance.*`, `docs.*` and research check.
- `test_midi_output-output.txt`: QtTest output (9/9 functions including init and cleanup; rerun after convergence task T013 added the missing-device refusal).
- `core-configure.log`, `core-build-debug.log`, `ctest-core-debug.log`: the Qt-free core preset passed 262/262, including `core.midi_output_standalone`. The `static_assert` on `kResetControllersPerChannel == 4` is in that check.

## Defects found during the run

- My first timing expectation was wrong, not the code. The first note-off is due at 400 ms, because a 384-tick note at 120 BPM lasts 0.4 s. The "nothing early" probe moved to 398 ms.
- The Transport menu's access keys clashed: "MIDI &panic" took P, which already belongs to Play/Pause. The command is now "MIDI pa&nic (all notes off)" (Alt+N, N).

## What the tests show (MOCK)

- No output device is opened at startup. The remembered `midi/outputDevice` is only preselected in the dialog. Choosing opens the device, and None closes it.
- Play external sends, in order:
  1. the program change at time 0;
  2. the controls and notes of audible tracks at their times (a muted track sends nothing);
  3. at equal times, the note-off before the repeated note-on.
- At the end of the song the safe reset is sent: 64 controller messages (CC 64, 120, 121 and 123 on each of the 16 channels) followed by the device reset.
- The safe reset is also sent on Stop, Panic, a device change, a restart and closing the studio. Each of these paths was stopped in the middle of a note. The struck note received its note-off before the 64 controller messages, and no note-on was left without a note-off. Panic while idle sends the 64 messages and the device reset.
- Device loss in the middle of playback stops playback and reports "disconnected". After that, nothing is attempted on the lost device, including panic, and no other device is opened.
- The refusals are "no output" and "nothing to play".
- In-app Play stops external playback (with the safe reset), and Play external stops the in-app transport.
- A song edit during playback does not change the material already playing. Output never changes the song.
- The dialog's output combo and status are named and have no naming defects. `actionPlayExternal` and `actionMidiPanic` are in keyboard.md.

## Limitations

- Real-device timing depends on the system timer resolution and the driver, and is not measured. The 2 ms bound applies to the mock clock only.
- MIDI clock, song position and system exclusive are not sent. The preview-only mixer trims (MG-516) apply only to the in-app renderer.
