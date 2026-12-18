# Research: MG-3686 title-anchored briefs and per-parent provenance

Backfilled 2026-12-18 under the owner's 12-17 rule. plan.md ("Research decisions", R1-R9) holds the design
decisions in full; this file is their one index, together with the six clarifications of 12-18 (spec.md). No code
change.

## Design decisions (plan.md)

| Id | Decision | Rationale | Alternative rejected |
|---|---|---|---|
| R1 | The record is its own file beside post.json | re-proof compares post.json byte for byte; computeAttempt stays unchanged | a `provenance` block in post.json (would quarantine every archived attempt) |
| R2 | The record file is registered as an MG-3659 `provenance` step event | `factory state` reports unrecorded files | leave it unregistered |
| R3 | Accept classifies the parent; it does not search | O by pinned hashes, forward by contract path, legacy step id accepted; Music's chains keep working | a global record search |
| R4 | The historical transform is known only on a byte match | no record ties each edit to a session (R10-1); more would be invented | inferring edits from diffs or titles |
| R5 | A step record is a forward record with cohort `step` and `parent_record_sha256` | one schema, one check | a separate step schema |
| R6 | The anchor is a label, not a gate (`anchor_mismatch` flag) | the brief is a writing instruction; checks belong to accept | refusing the send |
| R7 | Accept's provenance step runs in `main()`, outside `accept()` and `verdict()` | the 128-142 and chain_revoked rule hashes cover those sources; Music's credit must not change | editing `accept()` |
| R8 | The song record allows the step name `provenance` | older records stay valid | a new event kind |
| R9 | `addAttemptProvenance` is public | planted records can test `absent`, `ok` and every code | testing only through a full re-proof |

## Clarifications of 2026-12-18 (spec.md, reversible lead decisions)

| Question | Decision | Alternative |
|---|---|---|
| How accept finds a non-O parent's record | optional `provenance` path on the contract's parent entry, relative to the contract folder | global search |
| When a parent "is O" | both pinned chart and MIDI sha256 equal the original's | chart hash alone |
| Where the send record comes from | the runner's `record.json` in the reply folder (as MG-3681); absent means every send field `unknown` | defaults |
| Arm hash bytes | the run pin's `arm` object as pinned JSON text; no run pin means `unknown` | re-serialized JSON |
| Refuse every unrecorded non-O parent? | no: `provenance_mismatch` always; `provenance_missing` for cohort factory or `--require-provenance`; otherwise reported `missing` (Music's runs unchanged) | refuse by default |
| Historical inventory format | TSV: title, v1_chart, v1_midi, v2_chart, v2_midi, submission; empty cells become `unknown`; paths relative to the inventory | JSON |

## Scope exclusions

R10-8 and O-5 are withdrawn (reframe correction of 12-18) and not built. Wiring Music's experiment scripts to the step
command is out of scope (spec Assumptions).
