# Quickstart: validate MG-1434

1. Reconfigure (new gui test file is globbed), build `mg_studio_tests` through the build token.
2. `ctest --preset agent-ninja-release -R "gui\.midi_input\.reconnect_same_name|test_midi_input|test_midi_recording" --timeout 900`.

Expected: armed + replug of "Keys A" reopens it once (no other device), the next take records into the armed track, the status shows the median
of the injected delays; with only "Keys A (2)"/"Keys B" listed nothing opens; unarmed devices are not reopened (MG-521 tests unchanged).
