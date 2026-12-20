# Research: Append-only attempt ledger per stage (MG-2092)

## A separate ledger file

- Decision: `<run dir>/attempts-ledger.jsonl`, separate from `mg_evidence run`'s `attempts.jsonl` and from the lane log.
- Rationale: `mg_evidence run` rewrites its `attempts.jsonl` per run and is byte-compared with the Python oracle; changing
  it risks that parity. The lane log is free text owned by the driver.
- Alternatives considered: making `mg_evidence run` append (breaks oracle parity); keeping attempts only in the lane log
  (no structure, no duplicate check).

## Append without rewriting

- Decision: read the file, check it, then write old bytes + new line through the existing atomic writer; refuse if the
  old bytes changed (the check is on the same read).
- Rationale: one code path for all platforms; the old bytes are written back unchanged, so the earlier lines stay
  byte-identical, which the test checks.
- Alternatives considered: opening in append mode (no atomic replace on a crash mid-line).

## Checks

- Decision: damaged (a non-object line, a wrong schema, no final LF) → refused; duplicate (cell, attempt, status) →
  refused; attempt lower than the highest written for that cell → refused. Nothing written on refusal.
- Rationale: matches the spec's planted refusals; attempt numbers are a sequence per cell.

## Lane-switch integration

- Decision: announce reads and checks the ledger first, then writes spec, marker, lane log, ledger (attempt 1 if absent,
  then attempt 2) in that order.
- Rationale: a damaged ledger must refuse the whole step with nothing written (spec FR-005); existing refusals keep their
  no-write guarantee.

## Secrets

- Decision: rely on the runner's general secret-like argument check (exit 5, `evidence.validation.secret_like`).
- Rationale: it already runs on every argument before any command.
