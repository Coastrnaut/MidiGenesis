# Quickstart: MG-3703

1. Build Release (agent wrapper). 2. Make a list:
   `printf 'a.mid\nb.mid\n' > list.tsv` beside two MIDI files.
3. `midigenesis_studio_core studio metrics batch --list list.tsv --all --out t.tsv --json` -> summary with rows 2.
4. Run again into t2.tsv: `sha256sum t.tsv t2.tsv` equal; same with `--jobs 4`.
5. Compare one file with `midigenesis analyze a.mid --all`: every metric value equal, empty cells where unknown.
6. Tests: `ctest --preset agent-ninja-release -R "metrics_batch"`.
