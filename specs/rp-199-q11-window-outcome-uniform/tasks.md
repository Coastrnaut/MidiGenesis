# Tasks: Q11 window outcome, uniform or prospective (RP-199)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/q11-input-files.md, quickstart.md
**Folder**: `docs/lab/research-review-audit/agents-1210b/q9-q11/` (`Q/` below)
**Tests**: none as code; validation by quickstart.md.
**Blocked tasks**: marked **BLOCKED**; they stay unticked.

## Phase 1: Setup

- [X] T001 Confirm `Q/` exists and that no q11 file exists yet.

## Phase 2: Foundational

- [X] T002 Re-read b98 part 4 §3, b108 §Q11, design v6.5 §6, §7 [v6: M3], §10 (refusal signal, halts) and the glossary; quote v6.5 lines 107-108 (file, commit) for `Q/q11-rule.md` §9.

## Phase 3: User Story 1 - frozen Q11 rule (P1)

- [X] T003 [US1] Write `Q/q11-rule.md` §1-§4 (scope; inputs; linkage test incl. duplicates; window outcomes in decision order per research D2, D3 and spec Clarifications).
- [X] T004 [US1] Write `Q/q11-rule.md` §5-§10 (Q11 under A; variant B by the v6.5 rule and the Q1/Q10 consequence per research D4; missing evidence and halts; reporting incl. cause class per FR-009; design placement; departures and limits).

## Phase 4: User Story 2 - planted fixtures (P1)

- [X] T005 [US2] Write `Q/q11-cases.md` negatives: b108 (a)-(e), the rewritten-stop-reason planted negative, missing result.json, halt with `not_attempted`, conflicting duplicates, sha mismatch, context exhaustion, instrument and ambiguous cases; each with outcome, cause class, Q11 (A) = 0 and the B consequence.
- [X] T006 [US2] Add positives: clean single-window and multi-window, recovered truncation, commentary omitted, refusal-like text repaired, identical duplicates; each with Q11 (A) = 1; add counts.

## Phase 5: User Story 3 - variant record (P2)

- [X] T007 [US3] Write `Q/q11-variant-record.md` (state `open`; branches A and B per data-model; exposure field; refusal conditions) and add the mixed-protocol negative (V-01) to `Q/q11-cases.md`.

## Phase 6: Polish

- [X] T008 Write `specs/rp-199-q11-window-outcome-uniform/handoff-engineering.md` (MG-1134 window outcomes, linkage, fixtures; Q10 B-clause note for MG-1149; design keep-note for the RP-190 writer) with hashes.
- [X] T009 Hash `Q/q11-rule.md` and `Q/q11-cases.md`, run quickstart steps 1-7 and write `specs/rp-199-q11-window-outcome-uniform/status.md`.
- [ ] T010 **BLOCKED (MG-1134 `q11-wire-linkage-report.json` on the candidate build)** Compare the report with `Q/q11-cases.md` row by row; record matches in status.md.
- [ ] T011 **BLOCKED (design writer, RP-190)** Rule hash placed in the design text before H1; record the design file and line in status.md.
- [ ] T012 **BLOCKED (RT, non-writer)** RT PASS record naming both hashes.
- [ ] T013 **BLOCKED (H2 outcome: F0 exit receipt for sub-check 11)** Fill `Q/q11-variant-record.md` with A or B.

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008 -> T009. T010 after MG-1134; T011, T012 after T009;
T013 after T010 and H2.

## Parallel opportunities

None worth splitting (one writer, three short files).

## Implementation strategy

MVP = US1 + US2 (rule and fixtures, the F0 sub-check 11 inputs). Then the variant record and handoff.

## Phase 7: Convergence

- [X] T014 Add a clean single-window positive (P10) to `Q/q11-cases.md`, update the counts, re-hash and update status.md and handoff-engineering.md per T006 (partial)
