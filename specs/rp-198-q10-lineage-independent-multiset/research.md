# Research: RP-198 Q10 decisions

## D1. Origins

- **Decision**: the five origins and `unattributed` of design v6.5 §7 / b98 §2.1, verbatim definitions.
- **Rationale**: design of record. b85r6 §5.2's six-class list is mapped: `autonomous_native` -> `native_autonomous`;
  `fallback` -> `native_autonomous` if announced, `silent_fallback` if not; `unattributed` unchanged.

## D2. Cause classes

- **Decision**: decided in order on raw records. (1) Record check: every raw record NE5' needs (accepted answer bytes,
  delivered tool-result receipts, initial snapshot, wire `result` records) present, parseable, unduplicated and
  hash-consistent with the wire. (2) Rebuild: NE5' multiset vs final SMF multiset. (3) Sidecar check against the
  rebuild. Model-caused: records pass (1) and the rebuild differs from the SMF or a note has a non-qualifying origin.
  Instrument-caused: records pass (1) and rebuild equals SMF but the sidecar or a harness record (run label, binary
  identity) disagrees, is missing, truncated or duplicated; or a record fails (1) while the wire `result` proves an
  intact accepted answer. Ambiguous: a record fails (1) without that proof.
- **Rationale**: b108 Q10-1 definitions, made decidable; fail-closed.
- **Alternatives**: two classes only with ambiguous folded into model-caused (rejected: would hide instrument defects
  from the no-go).

## D3. Counting for no-go and sensitivity

- **Decision**: no-go counts instrument-caused + ambiguous; the instrument-excluded sensitivity excludes only
  instrument-caused.
- **Rationale**: both directions conservative.

## D4. Variant rows

- **Decision**: R7 fixtures split into one row per variant (25 rows) beside b85r6's 13.
