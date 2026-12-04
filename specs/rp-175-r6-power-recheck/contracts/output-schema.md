# Contract: power_recheck.py output

`python -I docs/lab/round6/tools/power_recheck.py` prints one JSON object (sorted keys, 2-space indent) and exits 0:

- `entries`: list of EntryRow (see data-model.md), ordered by id
- `coverage`: {contrast: 18, reanalysis: 3, missing: [], extra: []} computed from the experiments-r6.md index
- `e63`: E63Block
- `holm`: HolmSummary
- `seed`: 20261203

Exit 1 if coverage has missing or extra ids. No file is written.
