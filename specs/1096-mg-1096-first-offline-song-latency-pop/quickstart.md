# Quickstart: validate MG-1096

Prerequisites: Release build of the candidate; MG-1066, MG-1056, MG-1073 present; no build in quiet windows.

1. `ctest --preset windows-msvc-release -R "^ux\.first_offline_song" --timeout 900`
   Expected: three tests pass; the record shows journey `passed`, spy deltas 0, probe exit 0, events equal.
2. Negative check: `ux.first_offline_song_negative` passes because the planted call makes the journey fail.
3. Timing (measurement host, released quiet window only): run the timing mode with the PM's release file. Expected:
   `measured`, 1 cold + 5 warm samples, timed equals untimed. Elsewhere: `not_measured` with reason.
4. Human task: owner fills the template row for the SHA, or the row stays `not_evaluated`.
