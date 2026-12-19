# Quickstart: MG-3728

1. Build: `cmake --build --preset agent-ninja-release --target mg_core_tests midigenesis` (through the build token).
2. `ctest --preset agent-ninja-release -R "^(core\.chart_import|cli\.chart_import)$"`: both pass.
3. Planted cases in core.chart_import: named trumpet ch2 / bass ch8 -> TPT / BASS; unnamed programs 56 / 33 -> TPT /
   BASS with `lane_by_program` 2; unnamed drum pitch 38 -> SNARE; neither -> `lane_by_order`; after export the trumpet
   notes are on track "17 Trumpet".
4. Real-song check (Music/research, not committed): funk 001-003 lane roles match their source track names.
