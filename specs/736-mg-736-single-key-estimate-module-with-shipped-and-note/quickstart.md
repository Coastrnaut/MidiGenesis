# Quickstart: validating MG-736

Prerequisites: a warm slot with MG-728 reported done and main merged; configure re-run after adding sources
(`cmake --preset windows-msvc`, CMAKE_SUPPRESS_REGENERATION is ON).

1. Build Release (below-normal, -j 8, through the build token):
   `cmd //c 'start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8 & call exit %^errorlevel%'`
2. Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_key_modes|core\.r6_key_shipped_equivalence|core\.r6_key_notes_only_ignores_chords)"`
   prints `Total Tests: 3`.
3. Run them: `R6RX='^^(core\.r6_key_modes^|core\.r6_key_shipped_equivalence^|core\.r6_key_notes_only_ignores_chords)' cmd //c 'start /belownormal /wait /b ctest --preset windows-msvc-release -R %R6RX% -j 8 & call exit %^errorlevel%'`.
   Expected: each prints `<program>: OK` with counts (equivalence: 806 compositions x 2 modes, legacy fields bit-identical).
4. Full Release suite green; `core.metric_baseline`, regression pins and `governance.qt_free_core` unchanged and passing.
5. Gate (lead) builds and tests the core-release preset.

Expected outcomes are defined in [spec.md](spec.md) (SC-001..SC-005) and [contracts/key-estimate-api.md](contracts/key-estimate-api.md).
