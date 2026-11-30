# Quickstart: MG-251 Arrangement templates

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug --target test_arrangement_templates
ctest --preset windows-msvc-debug -R "test_arrangement_templates|test_song|test_generators|test_genre_profiles" --output-on-failure
```

Expected: `test_arrangement_templates` passes and prints counts (108 total, 100 new), duration bands, metres,
the minimum structural distance with closest pairs and the slowest compose time.

CLI: `midigenesis generate --preset ambient --form ambient_arc_long --seed 1 --out arc.mid` (4/4 on the CLI; the
template's metre is applied programmatically via `ComposeRequest`). Aliases work the same way.

Full gate: `scripts/run-gates.ps1 -Feature MG-251 -Steps "configure,build-debug,test-debug,build-release,test-release,core-configure,core-build,core-test"`.
