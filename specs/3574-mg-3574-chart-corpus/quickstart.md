# Quickstart: MG-3574 (operator procedure)

Preconditions: the factory processes have stopped, the 5-hour window has reset, and `studio chart` is registered (lead).

1. `studio chart manifest industrial "C:/GIT/MidiGenesis-out/runs/1 AI - Claude/industrial metal" C:/GIT/MidiGenesis-tmp/industrial/cli/replies --out C:/GIT/MidiGenesis-tmp/parity/industrial.tsv` and the same for funk (`funk`, `.../funk`, `C:/GIT/MidiGenesis-tmp/funk/cli/replies`). Expect 200 rows each and no skipped numbered folder.
2. Two-song first run: copy the header and the 035 / 002 rows into `C:/GIT/MidiGenesis-tmp/parity/first-two.tsv`; `studio chart corpus first-two.tsv --out first-two-table.tsv`. Report each as exact, documented mismatch (first difference) or failure.
3. Full run: `studio chart corpus industrial.tsv funk.tsv --out corpus-400.tsv --json`. Report totals per dialect and overall, raw first pass separately, and every non-match with its cause.
