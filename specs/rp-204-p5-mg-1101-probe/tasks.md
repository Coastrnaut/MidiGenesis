# Tasks: P5 and MG-1101 probe protocol check (RP-204, CR-24)

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md in `specs/rp-204-p5-mg-1101-probe/`
**Tests**: none requested (doc-only); receipts in quickstart.md are the checks.
**Rules for every task**: outcome-blind (no run folder, cells file, index, run-log result field or
rulings-2026-12-10.md); prune the holdout in any find/grep; no build, binary, token, ctest or send; no edit to
lead-owned or frozen files; no commit (the research lead commits).

## Phase 1: Setup

- [X] T001 Create the deliverable folder and record skeleton `docs/lab/research-review-audit/lanes/p5-check.md` (title, date EST, sources, outcome-blind statement)

## Phase 2: Foundational

- [X] T002 Record the protocol ref in `docs/lab/research-review-audit/lanes/p5-check.md` §1: path, commit beedadd2d, blob sha256 and order-file sha256 ("must match main; a second copy is never kept")

## Phase 3: User Story 1 - Research checks the P5 package before GO (P1)

**Goal**: one verdict per CR-24 condition with a re-checkable source. **Independent test**: quickstart steps 1-3.

- [X] T003 [US1] Write the funding-line verdict (protocol §2 quote; 5.00 inside O's 305 on key 5; 0.01 held) in `docs/lab/research-review-audit/lanes/p5-check.md` §2
- [X] T004 [US1] Record driver, test script and every `k5-p5-test*` log by path, sha256 and mtime (EST), quoting only summary/FAIL/TOTAL lines, in `docs/lab/research-review-audit/lanes/p5-check.md` §3
- [X] T005 [US1] Write the lane-rule table from the protocol text (FR-010) in `docs/lab/research-review-audit/lanes/p5-check.md` §4
- [X] T006 [US1] Write the GO-condition table G1..G6 with verdict (met / open / blocked) and unblocks-on in `docs/lab/research-review-audit/lanes/p5-check.md` §6
- [X] T007 [US1] Write lead asks (test failures, marker path, named GO log, first-send report) in `specs/rp-204-p5-mg-1101-probe/handoff.md`
- [ ] T008 [US1] Record "protocol commit precedes the first P5 send" from the lead's first-send report in `docs/lab/research-review-audit/lanes/p5-check.md` §6 (blocked: needs the lead's report of the first send)
- [ ] T009 [US1] Record the passing, lead-named no-send test log (sha256, "0 failed", no FAIL line) in `docs/lab/research-review-audit/lanes/p5-check.md` §3 (blocked: needs the lead's passing log)

## Phase 4: User Story 2 - The label "cost and process only, not evidence" is kept (P2)

**Goal**: label quoted and 0 P5 values in RC1/study text. **Independent test**: quickstart step 4.

- [X] T010 [US2] Quote the protocol's label and "cost and process outcomes only" text in `docs/lab/research-review-audit/lanes/p5-check.md` §5
- [X] T011 [US2] Run the grep pre-receipt over manuscript.md, technical-report.md and b105 part-1-design-v6.*.md; classify each hit; record commands and counts in `docs/lab/research-review-audit/lanes/p5-check.md` §5
- [ ] T012 [US2] Repeat the grep as the final receipt after the lead reports P5's ENDED mark, in `docs/lab/research-review-audit/lanes/p5-check.md` §5 (blocked: P5 ENDED)

## Phase 5: Polish

- [X] T013 Write `specs/rp-204-p5-mg-1101-probe/status.md` (done/blocked tasks, files written, checklist counts)
- [X] T014 Run quickstart steps 1, 2 and 5 and confirm hashes and checklist counts match the record

## Dependencies

T001 → T002 → US1 (T003..T009) and US2 (T010..T012) → T013 → T014. T008, T009, T012 wait on the lead (blocked).
Parallel: none (one file, written in one pass).

## Implementation strategy

MVP = US1 without the blocked tasks; US2 pre-receipt next; blocked tasks are ticked only when their input exists.
