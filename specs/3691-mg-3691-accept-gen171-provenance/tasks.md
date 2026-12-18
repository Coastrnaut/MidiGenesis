# Tasks: Review checks generator-171 provenance from the edit trace (MG-3691)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/accept-gen171.md, quickstart.md
**Tests**: requested by the spec (planted dev-fixture cases, SC-001..SC-005).

## Phase 1: Setup

- [x] T001 Confirm the branch builds (Release, agent-ninja-release) and record the current 128-142 and chain_revoked rule hashes with the scratch rule-hash script

## Phase 2: Foundational

- [x] T002 Add `GEN171_RULE` (non-generator ops `write`, `replace`, `changes`, `policy`, `input_policy`; default policy `keep-attack-count`; post-edit list cap 20) and trace reading in scripts/experiments/review/review_evidence.py: `read_traces(refs, folder)` accepts one mg.edit.trace/1, a list, a chart-tool result with `edit_trace` or `scopes[].edit_trace`; returns traces plus refusal reason (missing, sha256 mismatch, not an edit trace)
- [x] T003 Add the join in scripts/experiments/review/review_evidence.py: group traces by (before_sha256, after_sha256) into edits and order them as a path from the parent source sha256 to the final source sha256; refuse "the traces do not join the parent to the final" or "no edit between the parent and the final source"

## Phase 3: User Story 1 - Pure generator output (P1)

**Goal**: label gen171 and no attack-count cause on generator lanes. **Independent test**: planted prime_degrees-style morph with count change.

- [x] T004 [US1] Implement `gen171_provenance(traces, parent_sha, final_sha, track_of, policy)` in scripts/experiments/review/review_evidence.py: generator directives, generator notes per (lane, section, onset, duration, pitch) followed through later edits, generator lanes, label, generators list, gen171 section per data-model.md
- [x] T005 [US1] In scripts/experiments/review/accept.py: read contract `traces` (else `--trace`), map lane codes to track names via `midigenesis chart-extract` on the final source (one start per lane and section), call gen171_provenance, write `out["gen171"]`, and add the attack-count rule against the parent (inconclusive `attack count changed against parent on <lanes> (MG-3691 label <label>: ...)`) with exempt lanes per FR-007; counts against O stay report only
- [x] T006 [US1] Add `gen171_3691` to rule_table() and rule_modes() (enabled, blocking) in scripts/experiments/review/accept.py; update the module docstring (decision 171 paragraph)
- [x] T007 [US1] Planted test in scripts/experiments/review/tests/accept_test.py: a generator morph that changes a lane's note count on the funk-002 fixture, with its trace pinned: label gen171, generator id recorded, no attack-count cause

## Phase 4: User Story 2 - Post-edited generator output (P1)

- [x] T008 [US2] Implement post-edit detection (later edits on the path; mixed traces count every non-generator pitch/duration change or removal) and `--post-edit-policy keep-attack-count|allow` in scripts/experiments/review/accept.py and review_evidence.py
- [x] T009 [US2] Planted tests in scripts/experiments/review/tests/accept_test.py: re-pitched and shortened after generation (gen171+post-edit, listed post edits with fields, inconclusive by default, not under allow); velocity-only change stays gen171

## Phase 5: User Story 3 - No trace, no label (P1)

- [x] T010 [US3] Planted tests in scripts/experiments/review/tests/accept_test.py: no trace, wrong sha256, unreadable file, non-joining trace each give label refused with the contract's reason, never an error verdict; unchanged counts without a trace give no attack-count cause
- [x] T011 [US3] Batch path (MG-3641) in scripts/experiments/review/accept.py: candidates read `traces` when given; otherwise refused label

## Phase 6: User Story 4 - Versioned rule (P2)

- [x] T012 [US4] Add the kRuleVersions row "MG-3691" (new 128-142 and chain_revoked hashes) in include/midigenesis/orchestration/factory_reprove.h and a check in tests/core_standalone/factory_reprove_check.cpp
- [x] T013 [US4] Assert `gen171_3691` in the rule hashes in scripts/experiments/review/tests/accept_test.py

## Phase 7: Polish

- [x] T014 [P] Update docs/cli/README.md (rule versions list, the gen171 label and switch)
- [x] T015 Run targeted tests: cli.chart_accept, cli.chart_score_batch, core.factory_reprove, cli.factory_reprove
- [x] T016 Update existing accept_test expectations that relied on count changes without a trace (SC-005), if any

## Phase 8: Research review (lead decision, 2026-12-18)

- [x] T017 Going-forward cut `MG3691_SINCE` from step.json utc (`gen171.scope`, `gen171.would_be`) and `gen171.ancestors` in scripts/experiments/review/accept.py; cut in rule_constants
- [x] T018 Tests for the cut (before, at and after it; no record) and the ancestor row in scripts/experiments/review/tests/accept_test.py
- [x] T019 Record that chart-morph `input_policy` silence is a policy editor, not a catalogue generator, in spec.md and docs/cli/README.md
- [x] T020 Update the kRuleVersions MG-3691 hashes; rerun the targeted tests and the side-by-side

## Dependencies

T001 → T002 → T003 → T004 → T005/T006 → T007; T008 after T004; T009 after T008; T010-T011 after T005; T012 after T006 and T008 (final hashes); T013-T016 last.
Parallel: T014 with any story phase. MVP: Phases 1-3.
