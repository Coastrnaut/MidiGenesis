# Tasks: T1 and T2 reports from released files (RP-210)

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md in `specs/rp-210-t1-t2-reports/`
**Tests**: none requested; the plan's synthetic code checks and the quickstart greps are the checks.
**Rules for every task**: outcome-blind until T6 (no run folder, cells file, result.json, lane-log result field,
existing T1 result values or rulings-2026-12-10.md); prune the holdout in any find/grep; no build, binary, token, ctest,
send or driver run; no edit to frozen or registered files; no commit.

## Phase 1: Setup

- [X] T001 Create `docs/lab/research-review-audit/lanes/t1-t2-analysis-plan.md` skeleton (title, date EST, status "pre-registered, before T6", sources with sha256, outcome-blind statement, sections 1-8)
- [X] T002 [P] Create `docs/lab/research-review-audit/lanes/t1-t2-reports.md` skeleton (title, header slots for plan commit/sha256, protocol sha256, release record; sections T1, T2, RT)

## Phase 2: Foundational

- [X] T003 Write §1 sources (protocol 9c4900dd… with A1-A8, b4 fc202eee4, t2-order.txt 7438a6cc…, RP-208 record) and §2 the source rule ("protocol / ruling ref ____ / b4 default, no ruling") in `docs/lab/research-review-audit/lanes/t1-t2-analysis-plan.md`

## Phase 3: User Story 1 - Analysis plan fixed before any outcome (P1)

**Independent test**: every rule row has a source; quickstart steps 1-2.

- [X] T004 [US1] Write the T1 rule table (unit, pairing, outcome A1, estimand, interval method 10 + method 8 sensitivity at z = 1.644854, rules (a)-(c) with A2 half-line scaling, exclusions, sensitivity, stops, cost from billed USD) in §3 of `docs/lab/research-review-audit/lanes/t1-t2-analysis-plan.md`
- [X] T005 [US1] Write the T2 rule table (block, cells, outcome with A4 failure widening, three estimands, bootstrap rule, tokens and turns decision rules with the T2-5 tolerance, secondaries, incomplete blocks, field-map gate T2-4) in §4 of `docs/lab/research-review-audit/lanes/t1-t2-analysis-plan.md`
- [X] T006 [US1] Write the operational-event classification shared by both studies (G2 attempts, G3 provider-refused, G4 cap and budget stops, G5 USD; T2-1, T2-3, T2-7) with sources in §5 of `docs/lab/research-review-audit/lanes/t1-t2-analysis-plan.md`
- [X] T007 [US1] Write the analysis code (Newcombe methods 8/10 from RP-208; block bootstrap per T2-6) in §6 of `docs/lab/research-review-audit/lanes/t1-t2-analysis-plan.md`, run it with `python -I` on synthetic inputs only (RP-208 golden row; a toy 90% T1 table; a planted T2 table with a known tokens effect) and record outputs and code sha256
- [X] T008 [US1] Write the release-file trace rule and the RT list RT-1..RT-10 in §7-§8 of `docs/lab/research-review-audit/lanes/t1-t2-analysis-plan.md`
- [X] T009 [US1] List rules marked "b4 default, no ruling" for the research lead to confirm against the rulings file in `specs/rp-210-t1-t2-reports/handoff.md`

## Phase 4: User Story 2 - Report shells with traced slots (P1)

**Independent test**: quickstart steps 3-4.

- [X] T010 [US2] Write the T1 report shell (label "MIDI lane exploratory study T1, engineering share; not evidence" on title and captions; release-file table; figure slots each with "source: <file>, <field>"; differences-from-note slot) in `docs/lab/research-review-audit/lanes/t1-t2-reports.md`
- [X] T011 [US2] Write the T2 report shell (label "unfrozen build 8555d5e46, MIDI lane exploratory study T2; not evidence"; release-file table; per-cell table; estimand and decision-rule slots; A4 counts; secondaries) in `docs/lab/research-review-audit/lanes/t1-t2-reports.md`
- [X] T012 [US2] Write lead asks (T6 release record with paths and sha256, T2 field map file:line, attempt-2 suffix, which T1 half lines completed) in `specs/rp-210-t1-t2-reports/handoff.md`

## Phase 5: User Story 3 - Reports filled from released files and RT PASS (P2)

- [ ] T013 [US3] Record the plan's commit and sha256 in the `docs/lab/research-review-audit/lanes/t1-t2-reports.md` header (blocked: the research lead's commit)
- [ ] T014 [US3] Fill the T1 report from released files only, each figure with its file sha256 matched to the release record, and list differences from t1-report.md (blocked: T6)
- [ ] T015 [US3] Fill the T2 report from released files only, after accepting the lead's field map in a dated line (blocked: T6, field map)
- [ ] T016 [US3] Run the RT review by a non-writer against RT-1..RT-10 and record verdicts in §RT of `docs/lab/research-review-audit/lanes/t1-t2-reports.md` (blocked: T014, T015)

## Phase 6: Polish

- [X] T017 Write `specs/rp-210-t1-t2-reports/status.md`
- [X] T018 Run quickstart steps 2-5; outputs, labels and slot sources match

## Dependencies

T001, T002 → T003 → US1 (T004..T009) → US2 (T010..T012) → T017, T018 now; US3 (T013..T016) after the lead's commit
and T6.

## Parallel opportunities

T002 beside T001; T009 and T012 (handoff) beside the report shells; one writer per file otherwise.

## Implementation strategy

MVP = US1 (the hashed plan). US2 shells now; US3 after T6.

## Phase 7: Convergence

- [X] T019 Add a "source:" note to the T1.5 exclusion and operational-event lines and to every T2.6 bullet in `docs/lab/research-review-audit/lanes/t1-t2-reports.md` per US2/AC1, FR-005 (partial)
