# Research: MG-3610 · F03 baseline evidence

## R1. Join key

- Decision: join by title ID and installed version; identity, lead, credit and location from assignments.
- Rationale: takeover F03 text; IDs are stable across all sources, versions disambiguate V2/V3 files.
- Alternatives considered: join by file name (rejected: renamed or reordered files would change the table).

## R2. Input trust

- Decision: hash every input and compare it with the digest quoted in the 15:29 handoff and the F01 report; list each
  mismatch and missing file in the check record.
- Rationale: a silently changed input would move the denominator.
- Alternatives considered: trust modification times (rejected: not content identity).

## R3. Checkpoint 03.1

- Decision: unknown per title: not installed, no trust receipt, not a tier, never a parent (decision 109); the missing
  render folder is recorded.
- Rationale: no receipt, install or render refers to the 03.1 projects; their V3.1 selections score below 90.
- Alternatives considered: treat 03.1 as a newer V3 (rejected: no evidence ties it to an installed file).

## R4. Strict starting count

- Decision: recheck the seven V3s with the product scorer from a copied binary; keep the reported 7 as an earlier
  receipt and state the rechecked count with the failing check per title.
- Rationale: F24 rates need a verified starting count; the contract (8C, then 128) can reject a numeric pass.
- Alternatives considered: accept the reported 7 (rejected: not independently verified).

## R5. Fault cases

- Decision: list 18 cases with source and expected result; F14 (MG-3621) makes disposable copies and replays them.
- Rationale: the list must be fixed before F11 changes the baseline; originals must not be touched.

## R6. Private records

- Decision: keep all outputs in `MidiGenesis-tmp/f03` and `f03b`; cite by path and SHA-256 (table in quickstart.md).
- Rationale: CLAUDE.md and the ledger acceptance: private data out of git.
