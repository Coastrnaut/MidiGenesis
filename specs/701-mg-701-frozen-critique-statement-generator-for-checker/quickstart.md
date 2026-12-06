# Quickstart: MG-701

1. (authoring, once) `python -I scripts/experiments/validity.py critique capture --bin build/windows-msvc-ninja/Release`
   writes facts.json (needs the built studio binary and the Qt bin folder on PATH).
2. `python -I scripts/experiments/validity.py critique write` writes statements.jsonl, README.md, manifest.json.
3. `python -I scripts/experiments/validity.py critique test` prints `r6_critique_validation_set: OK`.
4. `ctest --preset windows-msvc-release -R "^(governance\.r6_critique_validation_set)"` lists 1 test and passes.
Expected failures: edit a label in statements.jsonl -> check names the statement; add `import critique_check` to
validity.py -> check names the import.
