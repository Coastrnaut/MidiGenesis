# Data Model: MG-2830

`result.key_report` (opt-in, `--key-report`), new fields:

- `denominator`: object
  - `basis`: string, fixed: "note duration in ticks of the pitched tracks (drums and percussion excluded)"
  - `total_ticks`: integer >= 0
  - `excluded_tracks`: array of strings (names, song order)
- `tracks`: array, one per pitched track (song order)
  - `name`: string; `role`: string (role name); `program`: integer 0..127
  - `ticks`: integer >= 0; `pc_ticks`: array of 12 integers >= 0
- Invariants: sum(tracks.ticks) == total_ticks; sum(pc_ticks[i]) == ticks per track; pc_histogram[i] == round6(sum_tracks pc_ticks[i] / total_ticks).

Fixture `tests/fixtures/lab/mg2830-p001-key-report.json`:
`{"schema": "mg.test.mg2830_p001/1", "prompt_id": "P001", "seed": 2026, "arms": {"A1": {"total_ticks": n, "tracks": [{"name", "role", "program", "ticks", "fsharp_ticks"}]}, "A2": {...}}}`
(the schema literal is a test-fixture id, not a product interface).
