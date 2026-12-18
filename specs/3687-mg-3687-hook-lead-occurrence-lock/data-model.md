# Data model: MG-3687

JSON shapes and codes are in [contracts/lock.md](contracts/lock.md) and plan.md "Data model"; this file names the
entities, their rules and states.

## Occurrence lock `mg.chart.occurrence-lock/1` (FR-001)
- Made only from an MG-3677 sidecar: `id_scheme` `mg.occurrence.id/1`, `sidecar_sha256`, `lead` (a sidecar lane),
  `hooks` [{logical_id, lane}] (at least one, sorted, unique, present in the sidecar, in the lead lane unless a named
  anchors phrase has role quote), `anchors` null or {sha256, phrases (sorted; roles hook, answer or quote)}.
- Any violation: `chart.lock.invalid`. Deterministic: the same inputs give the same bytes (SC-003).

## Join chain (FR-002, R3)
Ordered MG-3677 joins, one per applied step. Rule: the first join's `before_sha256` equals the lock's
`sidecar_sha256`; each later join's before equals the previous after. Otherwise `chart.lock.stale`.

## Lock check `mg.chart.lock-check/1` (FR-002)
- Fields: lock sha256, status, code, join count, `changed` [{logical_id, kind, occurrence_id, lane, section}] in join
  order; `kind` is the MG-3677 join kind (changed, trimmed, reverted or removed; added notes have no
  `logical_before` and never appear).
- States: `pass` (code null) | `refused` with `chart.lock.stale`, `chart.lock.occurrence_changed` or
  `chart.lock.invalid`.

## Review plan pin (FR-004, R7)
`occurrence_lock` {path, sha256}; the path is relative to the review work folder or absolute; a sha256 mismatch is
refused as a stale input. Absent: nothing changes (FR-005).

## Runner refusal (FR-004, R5, R8)
Per candidate, before scoring: the lock-check code, or `chart.lock.untraced` when a step changed the chart bytes
without an edit trace. A refused candidate fails with that code at the start of its reason and is not scored. Unchanged steps carry the sidecar
forward.

## CLI exits (FR-003)
`occurrences lock` and `occurrences lock-check`: 0 pass or written, 5 refused, 2 usage, 3 input or output.
