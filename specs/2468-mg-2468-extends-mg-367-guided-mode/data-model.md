# Data Model: MG-2468

## CandidateRecord (mg.candidate/1, extended, no version change)
- Existing fields unchanged.
- `edited_from` (optional string, record hash of the original candidate): present only on the person's edit. Rules: the original must belong to the same task, be stored and verified, and be undecided; `provenance.role` copies the original's role; `provenance.mock` copies the original's flag; base revision and token copy the original's.

## ModeDecision (mg.mode.decision/1, extended, no version change)
- `edited_from` (optional string): set only on a patch decision whose `candidate` is an edited record; equals that record's `edited_from`.

## EditedCandidate rules
- Identical content to the original → no record stored, the call returns the original (spec edge case).
- Several edits: all stored; the inbox offers the newest edit for the task that is neither decided nor discarded (no MG-509 rejection) and lists earlier ones as superseded.
- Discard: one MG-509 `candidate.rejected` record on the edited candidate version (person, rationale "edit discarded").
- Validation: the same checks as `storeIngestedCandidate` (note range, lengths) plus `checkLocksBeforeSaving(base, edited)`; refusal codes `cand.edit.invalid`, `cand.edit.lock`, `cand.edit.not_waiting`, `orch.guided.not_permitted`.

## CandidateAnalysis (in memory, never stored)
- added, removed, modified, tracks touched, lock check (ok | refused with lock names), measures (id → value | unknown) or "not available", failure reason.

## ModeTransitionMatrix
- Rows: (mode ∈ guided | collaborative | autonomous) × (from, to) of `taskTransitionTable()`.
- Cell: allowed | refused(code) | gated(code until approval).
