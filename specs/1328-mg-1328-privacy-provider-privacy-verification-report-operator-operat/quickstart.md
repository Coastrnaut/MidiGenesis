# Quickstart: MG-1328

Agent validation (planted inputs only, no provider):

```powershell
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests midigenesis_studio_core
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(backlog\.cap_0042\.ac01_measure_unneeded_personal_data_cloud|cli\.cap_0042_payload_report|core\.text_fold)$"
```

Expected: the clean planted record is minimal, the one-surplus record has surplus 1 (track_name, position 2), the
whole report is `not_minimal`, the plant is detected, and no planted personal value appears in the output.

Operator run (operator only, never an agent): on a recorded session audit kept with transcripts,
`midigenesis_studio_core studio privacy payload-report --input SONG --audit AUDIT.json --json`.
