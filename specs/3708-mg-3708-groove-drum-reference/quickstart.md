# Quickstart: MG-3708

1. Tests (synthetic only): `ctest --preset agent-ninja-release -R "metrics_batch|groove_reference"`.
2. Real run (offline, MidiGenesis-tmp; T = C:/GIT/MidiGenesis-tmp/groove-run):
   - `mg_evidence groove-reference list --info C:/GIT/MidiGenesis-tmp/groove/groove/info.csv --out T/groove-list.tsv --counts T/groove-counts.json`
   - `midigenesis studio metrics batch --list T/groove-list.tsv --all --part drums --drum-map resources/analysis/statistics/groove-roland-to-gm.tsv --window-bars 4 --jobs 4 --out T/groove.tsv`
   - write T/funk-list.tsv from status.tsv's `file` column (relative to funk/v3-best), then
     `midigenesis studio metrics batch --list T/funk-list.tsv --all --part drums --window-bars 4 --jobs 4 --out T/funk.tsv`
   - `mg_evidence groove-reference stats ... --out resources/analysis/statistics/groove-drum-reference-v1.json`
3. Check: rerun the stats step into T/ and compare bytes; scan the file for `.mid`, `drummer*/` paths and `/` paths.
Expected: the file holds aggregates only; the funk 200 shares are reported per metric.
