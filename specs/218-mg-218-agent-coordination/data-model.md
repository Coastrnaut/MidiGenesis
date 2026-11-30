# Data Model: MG-218 Agent coordination

## RoleProfile (extended)

| Field | Type | Rule |
|---|---|---|
| id, title | string | unique valid author id; non-empty title |
| stage | string | plan, analysis, proposal, critique, revision, review, coordination |
| responsibilities, inputs, outputs, limits | list of string | each non-empty |
| proposesChanges, mayUseProvider | bool | analysts, reviewer, critic, coordinator propose nothing |

## SessionBudget

maxSteps 16 (1..32); providerCallsPerRole 1 (0..4); providerCallsPerSession 4 (0..32); outputTokensPerSession 8192
(0..65536); proposalsPerRole 4 (1..8); proposalsPerSession 16 (1..32); findingsPerSession 256 (1..1024).

## SessionConfig

roles (empty = default order), brief (optional), budget, parallelWorkers 1 (1..4), seed, provider (null = offline),
model, critic flag threshold.

## SessionFinding

id `f<n>`, role, code, severity (info, warning, error), bar (1-based), bars, tracks, text (<= 300 bytes).

## Footprint

whole (bool), cells set of (track, bar), tracks set (whole-track), chordBars set, planPaths set.

## SessionProposal

id `s<n>`, role, stage, order index, request (MG-202 ChangeRequest), footprint, decision (kept, conflict, invalid,
over_budget), reason, pendingId, status (pending, staged, not_staged, restaged, withdrawn).

## RunLogEntry

seq, role, stage, event (start, finding, proposal, decision, staged, budget (also roles skipped by the step budget),
note, provider, parallel, error, cancel, restaged, withdrawn, status, truncated), message (<= 300 bytes, redacted).

## SessionStatus transitions

idle (also while a run is in progress) → awaiting_approval (plan staged) → idle → completed | budget_exhausted |
cancelled | failed; a bad configuration fails on the first run. Terminal states do not run again.
