# Contract: range row of `target check` (mg.target.check/1, unchanged schema id)

- `v4.gate[reason=range]`: parent-relative. `status` fail iff a lane adds out-of-range notes or widens its largest margin
  versus `v1`; `detail` is the list of failing lanes `{lane, v1_notes, v4_notes, v1_margin, v4_margin, kind}`.
- `v1.gate[reason=range]`: absolute, unchanged (`detail` = cell count).
- `target score`: `song.gate[reason=range]` absolute, unchanged.
- `faults.counts.range` and `faults.list` (family `range`) of both songs: unchanged.
- `editGates(...)["gate"]` carries the same parent-relative range row.
