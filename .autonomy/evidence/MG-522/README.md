# MG-522 MIDI recording: evidence

This was a worktree agent run on 2026-11-30, made on top of MG-521 (6317f6a). Input in every test is the MG-521 `MockMidiInputPort` (MOCK). Recording from a real keyboard is **owner-pending and was not performed**.

## Logs

- `red-phase-build.log`: the new tests did not compile before the implementation (C1083: `midigenesis/midi/recording.h` was missing).
- `ctest-release-targeted.log`: Release targeted suite, 87/87 passed. It covers:
  - the midi core checks and `test_midi_input`/`test_midi_recording`;
  - key audition, edit, the keyboard action map, accessible naming, focus traversal, studio and the document workspace;
  - all `ux.*`, `governance.*`, `docs.*` and research checks.
- `test_midi_recording-output.txt`: the QtTest output, 11/11 functions passed. This includes the convergence tasks: T013 checks that a take starts at the song playhead (1 s = tick 960) and at 0 when the song does not own the transport; T014 checks that a kept take in the workspace is the version "Record notes", authored by `user`.
- `core-configure.log`, `core-build-debug.log`, `ctest-core-debug.log`: the Qt-free core preset passed 261/261, including `core.midi_recording_standalone`.

## Problems found and fixed during the run

1. **Missing UX inventory and glossary rows.** The first targeted run failed `ux.glossary` and `ux.glossary_negative` because the UX glossary (MG-308) lists "take" as a word to avoid (it means Alternative there).
   - User-facing text now says "recording": the *Review recording* dialog, *Keep recording*, *Discard recording*, and the undo labels "Record notes" / "Record notes (quantized)".
   - Code and spec identifiers keep "take".
   - The capability-map rows were updated and the inventory was regenerated.
2. **Undo walk cleared the arm (test helper).** The test helper that counts undo depth walks undo back to the empty song. On the way, the armed track no longer exists, so the recorder correctly cleared the arm. The helper now re-arms afterwards. This matches the specified behaviour: deleting the armed track clears the arm.
3. **Modal box on a failed Keep.** A failed Keep showed a modal message box. That box blocked an offscreen test run until the ctest timeout (0xc0000409 after 300 s). The failure is now shown inline in the dialog summary, so nothing modal interrupts the review.

## What the tests show (MOCK)

- **Nothing is recorded without an explicit arm and Record.** Playing while not recording captures nothing.
  - Arming refuses locked and missing tracks.
  - Start refuses when nothing is armed ("Arm a track first"), when no input is connected, and while busy.
  - Disarming while recording stops the take first.
- **Placement.** Driver timestamps relative to the take origin are placed on the tempo map: 0, 500 and 1000 ms become ticks 0, 480 and 960 at 120 BPM.
  - The core check also covers a tempo change, to within 1 tick.
  - A key still held at Stop ends at the stop time.
  - An empty take leaves nothing pending.
- **Quantize preview.** It leaves both the raw take and the song unchanged. The oracle 10/470/1000 at a 240-tick grid gives 0/480/960 at 100% strength and 5/475/980 at 50%.
- **Discard** changes nothing.
- **Keep is exactly one undo step** that adds exactly the take, and undo restores the song serialization byte for byte. This holds for both raw and quantized keeps.
- **Locks:**
  - Locked notes on the target track and the locked track itself stay byte-identical.
  - If the armed track is locked after arming, both Keep and Start are refused. The song and the history are unchanged, and the pending take stays reviewable.
- **Input loss while recording** stops recording. The captured notes stay pending and are marked "input lost". Nothing is kept automatically.
- **Edits while a take is pending.** A song edited meanwhile receives the take as one step on top of the edit. Deleting the armed track clears the arm.
- **Song workspace (attached, MG-327 bridge).** A pending take creates no version. Keep creates exactly one version (the token sequence goes up by 1). Undo restores the earlier content.
- **Menu and dialog:**
  - Transport > Record arm active track is checkable and arms the roll's active track.
  - Transport > Record (Ctrl+Shift+R) starts and stops recording, and the status reads "Recording into Piano".
  - Stop opens the review dialog: grid 1/16, strength 100%, no naming defects. Its Keep button adds one step.

## Limitations

- There is no metronome, no recording during playback and no latency compensation. Only notes are recorded, not controllers.
- Arm state is per session (not persisted, FR-012).
