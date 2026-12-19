# Quickstart: MG-1463

1. Build: `cmake --build --preset agent-ninja-release` (through the build token wrapper in CLAUDE.md).
2. Run: `ctest --preset agent-ninja-release -R "^core\.arrangement\.final_chorus_lift$"`.
3. Expected: `final_chorus_lift_check: OK`. The program generates `song_key_lift` with seed 11, humanize on, lift 0 and
   lift +2, and checks every scenario of the spec (identical prefix, +2 pitched notes and chords, one key change,
   drums unchanged, the two errors).
