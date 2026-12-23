# Quickstart: MG-4191

1. Build mg_core_tests, mg_qt_tests and midigenesis_ws (Release, windows-msvc-ninja).
2. `ctest -N -R "^backlog\.mg_4191\."` lists the new tests; then run them through the test token.
3. Run the readers of the plan table (regex in tasks.md T001) and compare with the T001 before-state: only the listed
   `detail` keys differ.
4. By hand: a C major song with chords G7 then Am7 at its last phrase end, then
   `midigenesis_ws studio theory check --input SONG.mgproj --rules cad.type --json`: the last phrase end is
   `not_applicable`, reason `unknown_chord`, detail `vi7`.
5. Apply each planted-fault patch (tasks.md) once to a clean checkout: the matching test fails.
