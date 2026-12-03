# Quickstart: MG-632 Owner preference loop

Prerequisites: Release build (`cmake --build --preset windows-msvc-release`).

1. Rank the committed synthetic fixture, blank and filled:
   `build/windows-msvc/Release/midigenesis.exe listen rank --key tests/fixtures/listening_loop/key.json --sheet tests/fixtures/listening_loop/sheet-blank.csv --text`
   → `rated=0/8`, `no data`, every weight unknown, `consistency: unknown`.
   Same with `sheet-synthetic.csv` → a ranking, `consistency: 0.500 (1 of 2 repeated pairs)`,
   `owner_listening=no` and the synthetic note.
2. Build a package into the gitignored `out/`:
   `midigenesis listen package --variants tests/fixtures/listening_loop/variants.json --out out/listen/demo --key out/listen/demo-key.json`
   → the folder holds only `trial*_A/B` clips and `sheet.csv`; a `--key` inside `out/listen/demo` is refused.
3. Tests: `ctest --preset windows-msvc-release -R "listening_loop|preference_loop"` and the core-only preset.
