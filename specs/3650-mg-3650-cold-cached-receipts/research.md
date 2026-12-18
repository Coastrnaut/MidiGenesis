# Research: MG-3650

## R1. CPU scope

- **Decision**: reuse the runner's own job object reading (`cpu_seconds()`, moved to receipts.py). Its accepted scopes
  are "runner process tree (own job object)" on Windows and "runner process and waited-for children" elsewhere. Any
  other scope, including "runner process only (no job object ...)", gives `cpu_seconds: null`, `cpu_scope_own: false`.
- **Why**: the lesson was that the containing job counted unrelated processes. Recording a known-wrong number is worse
  than recording none.

## R2. Cache state

- **Experiment**: each unique choice's comparison is either reused (`cached`, a stored comparison record from an earlier
  run in the workspace) or computed. `reused` counts the cached rows that were scored, and `computed` counts the other
  scored rows. Aliases (in-run duplicates) are neither.
- **Morph**: `reused` is measurements read from the history folder plus checkpoint rows resumed. `computed` is
  measurements made in this run. In-run memory hits are neither.
- **State**: cold if reused is 0; warm if reused > 0 and computed is 0; mixed otherwise.

## R3. Write-once numbering

- **Decision**: `open(path, "xb")`, starting from 1 plus the highest existing number and moving to the next number on
  FileExistsError. Names are `receipts/run-NNNN.json` and `reports/result-NNNN.json`.

## R4. Speed pairing

- **Decision**: exactly two arms of equal size n ≥ 3. Ordered by `started_ns`, the arms must strictly alternate. Pairs
  are (A_i, B_i). The output gives each pair's wall and CPU values and the medians of B/A, with Python's
  statistics.median (a trivial median, not a statistical claim).
- **Refusal codes**: speed.damaged, speed.not_cold, speed.cpu_scope, speed.too_few, speed.unpaired,
  speed.not_alternating, speed.arm_mixed and speed.kind_mixed.
