# Quickstart: MG-2024

```text
cmake --build --preset agent-ninja-release --target mg_core_tests
ctest --preset agent-ninja-release -R "label_material_reuse"
```

Expected: `label_material_check: OK`; for seeds 1..5 of the pop form, chorus2 and chorus3 equal chorus1 and verse2
equals verse1 in chords and every track's notes (by offset); with the flag off the song is unchanged and the choruses
differ; a 16-bar and an 8-bar chorus are not shared and the reason is reported.
