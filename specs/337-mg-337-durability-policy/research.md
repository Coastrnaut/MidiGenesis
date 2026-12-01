# Research: MG-337 Durability policy

Sources are registered in docs/research/sources.json and docs/research/source-register.md; notes in
docs/round3/research/mg-337-durability-policy.md. Reused: S360 (WAL), S361 (pragmas), S368 (how to corrupt), S459
(atomic commit). New: S550 (SQLite result codes), S551 (FlushFileBuffers), S552 (Pillai et al., OSDI 2014).

## Decision 1: Durable mode is WAL + synchronous FULL (or EXTRA) + foreign keys ON, read back

- Rationale: in WAL mode synchronous FULL syncs the WAL on every commit (S361); a setting that the engine ignores is
  only visible by reading it back. journal_mode returns the effective mode as the pragma result (S361).
- Alternatives: trust the request (rejected: silent no-op on targets without WAL); NORMAL in WAL (rejected: may lose
  the last commits on power loss per S361).

## Decision 2: Rollback-journal fallback only by explicit choice; otherwise refuse

- Rationale: rollback journal (DELETE) with synchronous FULL is the classic atomic-commit design (S459) and remains
  durable at the process level, but readers block writers and it is a behaviour change, so it must be visible and
  chosen. WAL needs shared memory on one host (S360), so network locations are flagged (S374 via ADR).
- Alternatives: automatic fallback (rejected: "no silent fallback"); always refuse (rejected: leaves the user without a
  way to open a song on an unusual volume).

## Decision 3: Record the effective modes as a workspace event

- Rationale: the events table already exists, is bounded and append-only; no migration is needed; the record travels
  with the workspace and can be audited by an independent reader.
- Alternatives: a new table (rejected: unnecessary migration); a log file (rejected: separate from the workspace).

## Decision 4: "Saved" only from a successful commit result; failure sticky

- Rationale: autocreator.md section 5 item 4 (save failures sticky, pause paid requests). Error codes are mapped from
  SQLite primary codes (low 8 bits of extended codes, S550) to `ws.store.disk_full`, `ws.store.io`, etc.
- Alternatives: timer-based "saved" (rejected by section 5); clearing failure on any read (rejected: hides failure).

## Decision 5: Evidence limits

- A successful flush only covers what the OS and device honour; device caches may still lose data (S551 remarks on
  caching, S368 section on lying hardware). Crash-consistency depends on file-system persistence properties that
  vary (S552). Therefore only process-level and simulated-fault evidence is claimed; power-cut behaviour is not.
