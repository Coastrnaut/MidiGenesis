# Quickstart: MG-2071

1. Build: `cmake --build --preset agent-ninja-release --target mg_core_tests midigenesis` (through the build token).
2. Run: `ctest --preset agent-ninja-release -R "^backlog\.cap_0477a\.|^core\.genre_presets$|^cli\.presets_unchanged_mg3743$"`.
3. Expected: all pass. `midigenesis generate --preset trap --seed 1 --out t.mid` prints the drum-idioms note.
4. Band writer: `mg_core_tests genre_presets_check calibrate` prints per-preset metric ranges; trap and lofi rows in
   genre_profiles.cpp are updated from it if a band no longer holds.
