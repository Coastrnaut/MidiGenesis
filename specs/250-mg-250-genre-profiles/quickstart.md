# Quickstart: MG-250 Genre profiles

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug --target test_genre_profiles
ctest --preset windows-msvc-debug -R "test_genre_profiles|test_song|core\." --output-on-failure
```

Expected: `test_genre_profiles` passes and prints the profile count (52), per-family counts, the minimum pairwise
descriptor Hamming distance (>= 4) with the closest pairs, and the slowest compose time. `test_song` (historical
presets) and the `core.*` frozen baselines pass unchanged.

CLI: `midigenesis generate --preset bossa_nova --seed 3 --out bossa.mid` composes a new profile (4/4 metre
on the CLI; `profileRequest()` applies the profile metre programmatically).

Full gate: `scripts/run-gates.ps1 -Feature MG-250 -Steps "configure,build-debug,test-debug,build-release,test-release,core-configure,core-build,core-test"`.
