# Quickstart: DAW report schema 2 and exact comparator

Prerequisite: Release Ninja build of the slot (`mg_repo_check`).

1. Build (through the build token): `cmake --build --preset agent-ninja-release` (target `mg_repo_check`).
2. Run the new tests (through the test token):
   `ctest --preset agent-ninja-release -R "^daw\.reaper_schema" -j 4 --timeout 900 --output-on-failure`
   Expected: both pass; schema2 prints `reaper schema2 exact: OK (agree + 7 planted + 2 malformed)`.
3. Manual look at one planted case: copy `tests/daw/fixtures/odd_meter_schema2` to a scratch folder, change the Keys
   note at 480 from pitch 67 to 65 in `reports/odd_meter.json`, run
   `build/windows-msvc-ninja/Release/mg_repo_check.exe daw-reaper-reports <copy>`: exit 1, a `notes_exact DIFFER`
   line naming the 67 note as missing and the 65 note as extra; `note_counts` and `pitch_range` agree.
4. Regression: `ctest ... -R "^governance\.daw_(reaper|ableton)_reports$"` passes on the archived evidence where
   present (absent evidence prints "local evidence not available").

Host part (not run here): a REAPER run with the updated script writes schema 2 reports; that is an owner/operator
step (MG-1090/MG-1091). Until then R8F22-AC01/AC03 host parts are "not run".

## Results
(filled in by implement)
