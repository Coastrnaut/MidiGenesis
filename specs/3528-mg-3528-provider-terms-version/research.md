# Research: MG-3528

## R1 Where the check sits
- Decision: in `KeyRingSession::preflight`, right after the rollover decision and before any ledger change.
- Rationale: every paid API request on the key ring passes it (CLI, studio, GUI); one place cannot be skipped.
- Alternatives: a check at each entry point (real_validation, studio song, GUI): easy to miss one; rejected.

## R2 Ledger format
- Decision: keep `mg.keyring_ledger/1`; add an optional closed `terms` object per key, written only when set.
- Rationale: old ledgers load and save byte-identically (lead guard rail: no existing record bytes change).
- Alternatives: `/2` format: would rewrite every old ledger on its next save; rejected.

## R3 Key-shaped text
- Decision: refuse values that start with `sk-` or are 40+ characters of only letters, digits, `-`, `_`.
- Rationale: Claude keys start with `sk-` and are long runs of that alphabet; URLs and dates contain other characters.
- Alternatives: entropy test: harder to explain and test; rejected.

## R4 Which key is checked
- Decision: the key the preflight would reserve on (the active key on stay, the target on rollover); no check on stop.
- Rationale: matches "the record of each paid key ... a paid run refuses to start without that field"; a stop sends
  nothing anyway.
