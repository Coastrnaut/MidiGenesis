# Quickstart: MG-2374

Build `mg_core_tests` through the build token, then run
`ctest --preset agent-ninja-release -R "^orchestration\.orchestrator_texture$"`.
Expected: four `caught planted:` lines (texture_ignored, three_note_pairs, ranking_ascending, separation_only) and
`orchestrator_texture_check: OK`. The MG-211 unit test (`-R orch_orchestrator`) still passes.
