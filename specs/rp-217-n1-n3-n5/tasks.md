# Tasks: N1, N3, N5 (RP-217)

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md in `specs/rp-217-n1-n3-n5/`
**Tests**: none requested; quickstart counts and greps are the checks.
**Rules for every task**: outcome blind (no run folder, cells file, MidiGenesis-out content, lane-log result field or
rulings-2026-12-10.md); prune the holdout in any find/grep; no money, provider call, build, binary or token; no commit;
no edit to frozen, registered or lead-owned files. F = `docs/lab/research-review-audit/after-t6/rp217-n1-n3-n5.md`.

## Phase 1: Setup

- [X] T001 Create F with header (date EST, feature id, ledger acceptance verbatim, sources with commit, outcome-blind statement, the fixed-part / report-part rule) in `docs/lab/research-review-audit/after-t6/rp217-n1-n3-n5.md`

## Phase 2: Foundational

- [X] T002 Record the source table (doc, line, blob at the current commit) for N1, N3, N5 and rev b in the header of F

## Phase 3: User Story 1 - Fixed before the run (P1)

**Independent test**: quickstart steps 1-3.

- [X] T003 [US1] Write section N1 (inputs by rule, stage rule, defect classes, denominators, outcomes, strata by build sha and T2 cell, exclusions, run-log slot, empty report) in F
- [X] T004 [US1] Write section N3 (sources: stage 2, R-1..R-6, T1 loop_limit, T2 failed role loops; replay paths a/b/c; denominators; 0 provider calls; run-log slot; empty report) in F
- [X] T005 [US1] Write section N5 (RC1 bench cells; accepted = status ok and repairs <= 1; field accepted not read; denominators; run-log slot; empty report) in F
- [X] T006 [US1] Write the strata rule and the deviation-note slot in F
- [ ] T007 [US1] Record F's commit sha in F and status.md once the research lead commits it (blocked: research lead commit)

## Phase 4: User Story 2 - Run and report after T6 (P2)

**Independent test**: report rows complete, protocol sha cited.

- [ ] T008 [US2] Run N1 and fill its report and run log (blocked: T6 and MIDI lane close, scoped brief)
- [ ] T009 [US2] Run N3 and fill its report, run log and provider-call count (blocked: T6, checkpoint retention confirmed per run line)
- [ ] T010 [US2] Run N5 and fill its report and run log (blocked: T6)

## Phase 5: Polish

- [X] T011 Write `specs/rp-217-n1-n3-n5/status.md` (files, tasks done and blocked, checklist counts)
- [X] T012 Run quickstart steps that apply before the run (all except the after-run ones)

## Dependencies

T001 -> T002 -> US1 tasks (same file F: write in sequence) -> status and quickstart. The commit-sha task waits on the research lead. US2 tasks wait on T6 (and the named extra blockers) and run in order.

## Implementation strategy

MVP = US1 now (fixed material committed before any run); US2 after T6.
