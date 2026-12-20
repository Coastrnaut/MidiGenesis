# Quickstart: MG-1452

Build `reimport_candidate_check` and run `ctest --preset agent-ninja-release -R "^core\.candidate\.reimport_against_origin$"`.
Expected: `reimport_candidate_check: OK`. The test plants a song, exports version A, commits B on main, edits A's file
(2 notes added, 1 removed, 1 changed, 1 controller, 1 tempo change), re-imports it and checks heads, parent and counts,
then plants the five refusals and checks that nothing is stored.
