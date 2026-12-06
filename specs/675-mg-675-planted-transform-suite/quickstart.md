# Quickstart: Planted-transform suite (MG-675)

Prerequisite: a configured slot (`cmake --preset windows-msvc`).

1. Build: `cmake --build --preset windows-msvc-release -j 8` (through the build token in a slot).
2. Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_transform_suite)"` prints `Total Tests: 1`.
3. Run: `ctest --preset windows-msvc-release -R "^(core\.r6_transform_suite)"`; expected output contains
   `r6_transform_suite_check: OK`.
4. Regenerate the golden planted set after an intended generator change (bump the generator version first):
   `build/windows-msvc/tests/Release/mg_core_tests.exe r6_transform_suite_check tests/fixtures tests/r6/transforms/labels --write`
   (path of the runner may differ; `ctest -V` prints the command).
5. Write the planted songs as SMF for an experiment: add `--midi-out <dir>`.

Label fields: [contracts/planted-labels.md](contracts/planted-labels.md).
