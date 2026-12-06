# Research: Batch and script mode (MG-697, R6-070)

## R1 Atomicity mechanism
- Decision: draft branch from the target head + ONE restore commit (`ws::restoreVersion` on the target's DocumentBridge),
  guarded by a target-head check.
- Rationale: the prompt requires the R6-068 branch commands, not a new transaction mechanism; a restore appends one
  version whose content equals the draft head in one store transaction (SQLite write transaction), so the target is
  all-or-nothing even under a kill.
- Alternatives: three-way merge from the draft (may report conflicts for lock changes the draft itself made);
  one store transaction around all lines (new mechanism, rejected by FR-014).

## R2 Line execution path
- Decision: one shared `executeRequest` in the command core (params schema, base-revision check, handler, envelope).
- Rationale: a line must behave exactly like the same request given directly (FR-004).
- Alternatives: re-entering `run()` per line (would reopen and relock the project already held by the run).

## R3 References
- Decision: exact `{"$ref": "N.path"}` objects, N 1-based and earlier, dotted path into the line's response envelope.
- Rationale: matches the scope text (`3.result.revision`); explicit execution order (Pimentel et al. 2021).

## R4 Transcript identity and replay
- Decision: per line compare exit code, result sha256 (canonical JSON) and content hash; replay requires the recorded
  seed and clock and the recorded start content hash.
- Rationale: ids and timestamps derive from `--seed`/`--clock` (R6-061), so the same build replays byte-identically;
  Sandve et al. 2013 rule 1 (record every step).
- Alternatives: normalising ids out of result hashes (hides real differences).

## R5 Build identity
- Decision: header `build` = `mg::thisBuild()` (source commit, compiler with full version, build type, engine
  version) plus `binary_sha256` marked informational; the preset is not known to the binary and is recorded by the
  experiment manifest.

## R6 Kill census method
- Decision: the Round 3 fault harness pattern (tests/fault): helper process on a real SQLite workspace killed by
  `TerminateProcess` from inside (line probe or the store's test-only statement hook), parent reopens and verifies.
- Rationale: process-kill evidence at exact, counted points; no hardware power-cut is claimed.
