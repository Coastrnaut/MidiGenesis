# Quickstart: verify MG-616

Run in the repository (or the slot) root, Release build present.

1. `cmake --build --preset windows-msvc-release -j 16`
2. `ctest --preset windows-msvc-release -R "test_mgl_corpus|test_mgl_robustness|test_mgl_schema|cli.mgl_corpus" -j 16`
   - expected: all pass; `test_mgl_corpus` reports the new slots passing.
3. Core: `cmake --preset windows-msvc-core`, `cmake --build --preset windows-msvc-core-release -j 16`,
   `ctest --preset windows-msvc-core-release -R "mgl_corpus" -j 16`.
4. Evidence numbers: `python -I .autonomy/evidence/MG-616/measure.py build/windows-msvc/bin/Release/midigenesis.exe
   tests/fixtures/mgl/corpus out/mg616-after` gives gate, pins and per-track/per-section line metrics; compare with
   `.autonomy/evidence/MG-616/before.json`.
5. Hash table: `.autonomy/evidence/MG-616/hash-changes.md` lists each changed pin with its reason.
