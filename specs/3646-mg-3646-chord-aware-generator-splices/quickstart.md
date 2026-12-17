# Quickstart

From the slot root with a Release build in `build/windows-msvc-ninja/Release`:

1. `midigenesis preview <pitched strategy> --seed 3 --key A:minor --chords i,iv,v,i --out a.mid --fit-report a.json`
   prints a `fit` line; `a.json` lists the moved notes. Every strong-beat note is a chord tone, every note is in A minor.
2. Same with `--key A:harmonic_minor --chords i,iv,V,i`: bar 3 strong beats are E, G# or B.
3. `midigenesis preview <strategy> --fit-parent tests/fixtures/chart/funk-002.mgchart --dialect funk --section 3 --lane CLAV
   --out b.mid --fit-report b.json`: source `estimated`; on `fit-v2.mgchart`, source `declared`.
4. Run twice: identical bytes.
5. `ctest --preset agent-ninja-release -R "^cli\.preview_fit$"` runs all of this plus the byte-identity and splice checks.
