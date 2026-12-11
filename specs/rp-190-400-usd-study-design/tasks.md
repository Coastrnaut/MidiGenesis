# Tasks: RP-190 400 USD study design to an H1-lockable text

**Input**: specs/rp-190-400-usd-study-design/ (spec.md, plan.md, research.md, data-model.md, quickstart.md)
**Deliverable**: `specs/rp-190-400-usd-study-design/lock-readiness.md` (R below), `design-notes.md` (N), one appended
section in `docs/lab/paper/findings-backlog.md`
**Tests**: none as code; quickstart.md checks

## Phase 1: Setup

- [X] T001 Create R with header (date, outcome-blind and holdout statement, design blob 0f22c0c34, sources with commits, verdict key MET / NOT MET / BLOCKED per FR-009) in specs/rp-190-400-usd-study-design/lock-readiness.md

## Phase 2: Foundational

- [X] T002 Extract the design v6.6 blob at 0f22c0c34, the v6.5 dispositions (f8ed5578f), b136 (6ea69dd64) and steer.md (844e3741f) to the scratchpad with `git show`, read-only

## Phase 3: User Story 1 - lock-readiness record (P1)

**Independent test**: quickstart steps 2, 4, 5

- [X] T003 [US1] Write §1 disposition coverage: 25 rows (b140-F1..F20, b141-1..5) with disposition, v6.5 sections and v6.6 marker grep count in R
- [X] T004 [US1] Write §4 literal check: L2, L3, L6 b136 text vs the design §23 and §23a cells (SC-004 rule), difference count and blank owner cell count in R
- [X] T005 [US1] Write §6 dry hash: `git cat-file blob` checks (CR count, Appendix Z heading count, byte end) and sha256 labelled "dry, not H1" in R
- [X] T006 [US1] Write §7 reviews: ST PASS and RP-196 50-line PASS shown BLOCKED with actors; ST never filled by research in R

## Phase 4: User Story 2 - arithmetic re-run (P1)

**Independent test**: quickstart step 3

- [X] T007 [US2] Write a `python -I` program from the formulas only (§13 U and rho, §14 n_G, §23a F6 E_avail and g_max, §13.3 V, §9 F4), run it from the scratchpad, and record program, output and the computed-vs-stated table (N = 3; N = 4 Appendix Z values; W formula, value BLOCKED on MG-1127) as §2 of R

## Phase 5: User Story 3 - steer §8 value table (P1)

**Independent test**: each row cites a design line

- [X] T008 [US3] Write §3: one row per steer §8 value (>= 2 of 8; 2..14 of 16; 16U <= 40,000,000; 20%; 10 points; 0.10/0.90; no automatic second pilot; at-cap estimand) with design line, condition, match note and an empty ST column in R

## Phase 6: User Story 4 - findings placements (P2)

**Independent test**: quickstart step 6

- [X] T009 [US4] Write §5: 6 rows (FB-071, 072, 073, 075, 076, 078) with v6.6 section or not-applicable reason, holding row and commit in R
- [X] T010 [US4] Append one dated section "12. RP-190 placements" with the same 6 rows to docs/lab/paper/findings-backlog.md (no other line changed)

## Phase 7: Polish

- [X] T011 Write N with every defect found (line, finding, proposed text) or "none found" in specs/rp-190-400-usd-study-design/design-notes.md
- [X] T012 Write the verdict summary (7 items) at the top of R and run quickstart steps 1-7
- [ ] T013 BLOCKED (ST, non-writer): ST ticks the §3 table and gives ST PASS on the design
- [ ] T014 BLOCKED (non-writer reviewers, RP-196): 50-line PASS before the lock
- [ ] T015 BLOCKED (research lead): commit the record and the findings-backlog section; the commit sha becomes the placement commit of §5

## Dependencies

T001-T002 first; T003-T009 in any order after T002 (all write sections of R, so serial in one file); T010 after T009;
T011-T012 last. T013-T015 wait on others.

## Parallel examples

None in one file; T010 (findings-backlog) and T011 (design notes) touch different files and can run beside each other.

## Implementation strategy

MVP = US1 + US2 (verdicts and arithmetic); then US3, US4; polish.

## Phase 8: Convergence

- [ ] T016 BLOCKED (PM/owner): rule on DN-1 (G2(a) 2+ vs 3+ of 8) and DN-2 (G3 20%/10 points vs 0.10/5 points) so that steer §8 and the design carry one value each, then re-run lock-readiness.md §3 per FR-003 / US3 (partial)
- [ ] T017 BLOCKED (design writer, after the non-writer review of v6.6): apply DN-1..DN-5 as ruled in the next design version and re-run lock-readiness.md §1-§6 on its blob per FR-007 (partial)
