# Research: MG-146

## R1 Where the rules live
- **Decision**: add the rules to `ledger.validate`.
- **Rationale**: `cmd_set` already refuses any state change that leaves a validation error for that feature, so new rules automatically block fabricated passes at the moment they are recorded.
- **Alternatives considered**: a separate audit script. Rejected because it would duplicate state handling and could drift from the validator.

## R2 Stale evidence definition
- **Decision**: a pass is stale when any commit reachable from HEAD but not from the gated revision touched that feature's `spec.md` or `plan.md`.
- **Rationale**: these two files hold the promise the evidence was gathered against. Ticking a task or checklist box, or appending an evidence note, does not change that promise.
- **Alternatives considered**: any change in the spec directory. Rejected because post-gate bookkeeping, such as ticking T009, would flag every feature.

## R3 Probe of the current ledger (2026-11-30)
- **Decision**: repair the two gaps found by ticking the unticked bookkeeping tasks, with a note citing the evidence for each.
- **Rationale**: the probe found exactly two passing features with an unticked task, and in both the work is evidenced:
  - MG-138 T015: gate manifest and ledger record exist.
  - MG-222 T014: commit a4bb07d exists.
- **Alternatives considered**: re-gating. Not needed, because the work is already evidenced. All other passing round-2 features met every proposed rule.
