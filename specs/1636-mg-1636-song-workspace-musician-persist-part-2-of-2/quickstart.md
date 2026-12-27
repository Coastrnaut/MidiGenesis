# Quickstart: MG-1636

1. Build `mg_core_tests` (agent preset) and re-run `cmake --preset windows-msvc-ninja` once (new test registration).
2. `ctest --preset agent-ninja-release -R "^backlog\.cap_0229\.ac01_"` → prints `overdub_latency_check: OK`.
3. Rerun `ctest -R "^core\.midi_recording_standalone$|^backlog\.cap_0204\.ac01_"` (recording and count-in unchanged).
Expected: the planted 40 ms take lands on the beats; replace removes only bar 2's notes; one commit, one undo.
