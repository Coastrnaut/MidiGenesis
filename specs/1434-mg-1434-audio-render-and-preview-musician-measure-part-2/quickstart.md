# Quickstart: validate MG-1434

1. Reconfigure (new gui test file is globbed), build `mg_studio_tests` through the build token.
2. `ctest --preset agent-ninja-release -R "gui\.midi_input\.reconnect_same_name|test_midi_input|test_midi_recording" --timeout 900`.

Expected: armed + replug of "Keys A" reopens it once (no other device), the next take records into the armed track, the status shows the median
of the injected delays; with only "Keys A (2)"/"Keys B" listed nothing opens; unarmed devices are not reopened (MG-521 tests unchanged).

## Results (2026-12-20, Windows Release, agent-ninja, offscreen)

- `gui.midi_input.reconnect_same_name` passed (1.8 s): 1 reopen of "Keys A" at its new index, 0 opens for "Keys B" / "Keys A (2)", next take
  recorded into the armed track, status "... (input latency 4 ms, measured)".
- `test_midi_input` (MG-521, unchanged) passed; `test_midi_recording` passed; `test_audio_integration` passed.
