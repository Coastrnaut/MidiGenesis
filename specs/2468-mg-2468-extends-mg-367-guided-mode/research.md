# Research: MG-2468

## R1 Where the edit is stored
- Decision: a new MG-363 candidate record for the same task, base = the original's base revision/token, candidate version saved on the original's draft branch as a person version, with optional `edited_from` = original record hash.
- Rationale: approval already goes through `approveCandidate` (compare-and-commit against the record's base token, hash equality), so the edit reuses the whole MG-367 approval path and the stale-base refusal.
- Alternatives: editing on the target branch (breaks FR-009, writes before approval); mutating the original record (breaks content addressing and provenance).

## R2 Keeping old records byte-identical
- Decision: `edited_from` is written only when set, like MG-382's optional `branch` member in `candidateRecordToJson`; same for the decision event.
- Rationale: records stored before keep their hashes; missing member = MG-367 route (spec FR-011).

## R3 Analysis source
- Decision: `CandidateRecord.evaluation` (stored at storing time: counts, footprint, base/candidate symbolic measures) plus `checkLocksBeforeSaving(base, candidate)` from lock_check.h, computed in `buildApprovalInbox` for guided patch items.
- Rationale: no new metrics (decision 325), no CHART change; offline and deterministic. Records without measures show "measures not available".
- Alternatives: running the critique roles (provider calls, refused by FR-007).

## R4 Keys
- Decision: Alt+I Edit candidate, Alt+Y Discard edit. The inbox already has A, R, C, P, O, U; the menu bar letters are F, E, G, T, N, V, H (mainwindow.cpp addMenu calls). Alt+E would hide the Edit menu (keyboard.md line 11 records the same conflict fixed for Generators export).

## R5 Plan revision cases
- Decision: no behaviour change; `planChoiceFor` already takes the newest decision for the current digest, and `planDigest` covers the whole task graph (title included or not). Tests only (AC-3).

## R6 Transition matrix
- Decision: `taskTransitionTable()` (23 MG-357 moves) times the three modes; each mode's `checkTransition` (guided, collaborative, autonomous) gives the outcome. The matrix is a constant table in `mode_matrix.cpp`, and the test runs every cell against the real controllers.

## R7 Policy version kept
- Decision: reuse `RunPolicyService::effectiveFor(task)`; the test saves version N+1 after a task started under N and checks the task still reports N and a later task reports N+1.
