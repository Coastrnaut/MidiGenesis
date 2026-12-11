# Tasks: RP-196 50 red-team lines with v6 text and a non-writer PASS

**Input**: specs/rp-196-50-red-team-lines/ (spec.md, plan.md, research.md, data-model.md, quickstart.md)
**Deliverable**: `docs/lab/research-review-audit/rp196-redteam-50-lines.md` (R below)
**Tests**: none as code; quickstart.md recounts logged in status.md (FR-010)

## Phase 1: Setup

- [X] T001 Create R with header (date, sources with commits, design commit 0f22c0c34, outcome-blind statement, PASS rule "only a named §25 reviewer who wrote none of v6-v6.6") in docs/lab/research-review-audit/rp196-redteam-50-lines.md

## Phase 2: Foundational

- [X] T002 Map each of the 50 ids to v6 §24 sections and v6.6 tag sections (scratchpad helper, not committed) and record the output summary in specs/rp-196-50-red-team-lines/status.md

## Phase 3: User Story 1 - 50-line table (P1)

**Independent test**: quickstart steps 1-3

- [X] T003 [US1] Write the 50 rows (fields per data-model.md: "50 unique ids; one group each; PASS cells empty at writing") in docs/lab/research-review-audit/rp196-redteam-50-lines.md
- [X] T004 [US1] Record n1/n2 evidence state from b98 (stats_r8 "T" labels; part-4 "Reasons for A (I)") in docs/lab/research-review-audit/rp196-redteam-50-lines.md

## Phase 4: User Story 2 - b140 annex (P1)

**Independent test**: quickstart step 1 (annex = 13)

- [X] T005 [US2] Write the 13-row b140 annex (F1-F13: v6.5 disposition, sections, v6.6 change, §25 group, empty PASS) in docs/lab/research-review-audit/rp196-redteam-50-lines.md

## Phase 5: User Story 3 - counts (P2)

**Independent test**: quickstart steps 2, 4, 5

- [X] T006 [US3] Write counts (source, severity, disposition, group; PASS 0/50 and 0/13; open blocker/major 33) and the list of what blocks the PASSes in docs/lab/research-review-audit/rp196-redteam-50-lines.md

## Phase 6: Polish

- [X] T007 Write specs/rp-196-50-red-team-lines/handoff-rp190.md for any design-text gap found (n1 b98 label; cites to re-check at RP-190 final)
- [X] T008 Run quickstart.md steps 1-5 and log results in specs/rp-196-50-red-team-lines/status.md
- [ ] T009 (BLOCKED: named reviewers, RP-190 final, receipts) Fill PASS columns for 50/50 lines and 13/13 annex rows (named §25 non-writer reviewers only, after RP-190 final text and the receipts of b105 part-1-v6-changes A-D) in docs/lab/research-review-audit/rp196-redteam-50-lines.md

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008; T009 waits on RP-190 final, named reviewers and
engineering receipts (not this agent). One output file, so no [P].

## Strategy

MVP = US1 table. US2 and US3 complete the countable state; T009 is the ledger acceptance and is done by reviewers.
