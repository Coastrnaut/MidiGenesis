---

description: "Task list for MG-3610 (F03 baseline evidence), retrospective"
---

# Tasks: MG-3610 · F03 Baseline evidence and 200-title inventory

**Input**: Design documents from `specs/3610-mg-3610-mgchart-baseline-evidence/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, quickstart.md

**Tests**: no CTest tasks; the inputs are private and cannot be committed. Each story's check is its own record
(quickstart.md).

Paths: `P/` = `C:/GIT/MidiGenesis-tmp` (private, outside git).

## Phase 1: Setup

- [X] T001 Hash every private input and compare it with the handoff and F01 digests; record mismatches and missing files in P/f03/checks.json (`mismatches`, `missing_files`)

## Phase 2: Foundational

- [X] T002 Write the read-only join and checkpoint comparison scripts beside their outputs: P/f03/cohort.py and P/f03/rpp31.py (no write to any input)

## Phase 3: User Story 1 - One fixed inventory of the 200 titles (P1)

**Independent Test**: checks.json shows rows 200, duplicates [], id_sets_equal true; two replays on the same inputs give
byte-identical outputs (checkpoint 03 render columns aside, against the 2026-12-16 records: T016).

- [X] T003 [US1] Join installed200, installed baselines and assignments by ID and installed version into P/f03/cohort.csv, one row per ID ("id unique; id sets of installed200, baselines and assignments equal")
- [X] T004 [US1] Add study (latest14 = goldlatest = title scores), overlay, control and timing-group columns to P/f03/cohort.csv ("study ⊂ V2; overlay ⊂ study; controls are the V3 titles and never a study parent")
- [X] T005 [US1] Record counts 7 + 14 + 179 = 200, study_inside_v2 and the field issues in P/f03/checks.json
- [X] T006 [US1] Replay the join on a scratch copy and compare cohort.csv and checks.json with P/f03 (zero additions): every
  value outside the checkpoint 03 render columns is identical; the checkpoint 03 columns follow the private folder drift
  recorded as a baseline correction in T016 (scope corrected 2026-12-17, see the T006 result below)

## Phase 4: User Story 2 - Checkpoint 03.1 and other unknowns (P1)

**Independent Test**: every row's unknowns include "sound evidence unknown"; all 7 checkpoint 03.1 rows say never a parent.

- [X] T007 [P] [US2] Compare checkpoint 03 and 03.1 projects per track into P/f03/rpp31.json and set ck03_1_status per title in P/f03/cohort.csv ("ck03_1_status never names a parent or install")
- [X] T008 [P] [US2] Write the unknowns column in P/f03/cohort.csv and the unknowns section in P/f03/predeclare.md (sound evidence, study-start lineage, Latest pairs vs goldlatest, the 061 render link)

## Phase 5: User Story 3 - Earlier receipts and the strict starting count (P2)

**Independent Test**: v3-check.md has one row per V3 (7) and a stated strict starting count; installed digests unchanged.

- [X] T009 [US3] Copy the Release scorer to P/f03b/bin and run it on each V3 against its V2 parent; raw output in P/f03b/suggest-raw.json and P/f03b/score-out.txt
- [X] T010 [US3] Parse both MIDI files per pair for onset, chunk and attack checks into P/f03b/midicmp.json
- [X] T011 [US3] Write the strict recheck table and the starting count with failing checks in P/f03b/v3-check.md, and the decision-128 verdicts in P/f03b/v3-check-128.md; the reported 7 stays as an earlier receipt

## Phase 6: User Story 4 - Fault cases listed before F11 (P2)

**Independent Test**: predeclare.md section 5 lists 18 cases with source and expected result; no original changed.

- [X] T012 [US4] List the 18 fault cases with source to copy and expected result in P/f03/predeclare.md section 5
- [X] T013 [US4] Predeclare the expected graph and decisions (replay adds 0, outside-study title may lead, closed route cannot lead on score) in P/f03/predeclare.md sections 3-4

## Phase 7: Polish and cross-cutting

- [X] T014 Confirm no private record is tracked in git, that no input was written (input digests unchanged) and no provider or network was contacted, and that this spec folder cites the records by path and SHA-256 only (specs/3610-mg-3610-mgchart-baseline-evidence/quickstart.md)
- [X] T015 Keep the 292 registration IDs out of the title table; they live in MG-3611's census (tests/catalog/metadata.json)

## Verification notes (2026-12-17, read only)

- T001/T014: a replay of the join on a scratch copy reports `mismatches: []` and `missing_files: []`, so the handoff
  inputs are unchanged; no private record is tracked in git (`git ls-files` finds none); the scripts write only beside
  themselves.
- T003-T005: cohort.csv has 200 rows and 200 distinct IDs; checks.json as in quickstart.md step 2.
- T007-T008: all 7 checkpoint 03.1 rows say not installed, no trust receipt, never a parent; all 200 rows carry
  "sound evidence unknown".
- T009-T011: f03b/bin holds the copied scorer; v3-check.md has 7 rows; v3-check-128.md has 7 verdicts.
- T012-T013: predeclare.md section 5 has 18 cases; sections 3-4 predeclare the graph and decisions.
- T006 at first NOT ticked (superseded by the T006 result below): the replay is byte-identical except the checkpoint 03 columns (cohort.csv ck03_*, checks.json
  `ck03_render` 7 -> 3, rpp31.json "0 projects"). The private checkpoint 03 render and project folders were reorganized
  after F03 (they now hold other titles), so the 2026-12-16 state cannot be replayed. The F03 records stand as captured
  (digests in quickstart.md); the replay of the handoff inputs themselves is unchanged.

## Dependencies

T001 → T002 → US1 (T003-T006) → US2 (T007, T008 in parallel) → US4 (T012, T013). US3 (T009-T011) depends only on T001
and can run beside US1 (it was agent B, in parallel with agent A). T014-T015 last.

## Implementation strategy

MVP is US1 (the fixed inventory). US2 completes the ledger acceptance (checkpoint 03.1 unknown). US3 and US4 feed F24
and F14.

## Phase 8: Convergence

- [X] T016 Run the join twice on the current inputs in two scratch copies, show cohort.csv, checks.json and rpp31.json byte-identical between them (determinism), and record the checkpoint 03 folder drift since F03 as a baseline correction in this file per T006 / FR-009 (partial)

T016 result (2026-12-17): two replays on the current inputs are byte-identical (cohort.csv sha256 2b8840d5…,
checks.json d7a0add1…, rpp31.json identical), so the join is deterministic. Against the F03 records they differ only in
the checkpoint 03 columns: the private checkpoint 03 render folder now holds 3 different V3 titles and the checkpoint 03
project folder yields no project for the 7 F03 titles. Baseline correction: the F03 records
(quickstart.md digests) remain the reference for the 2026-12-16 checkpoint 03 state; the handoff inputs themselves are
unchanged (0 mismatches). T006 stays unticked as written, because the 12-16 state cannot be replayed.

T006 result (2026-12-17, MG-3610 bind, scope corrected): the F03 records still hash as in quickstart.md step 1. A
replay of cohort.py on a scratch copy gives 200 rows with the same IDs and columns in the same order. Values differ
only in the checkpoint 03 render columns: `ck03_render` on 7 V3 rows, the `unknowns` text those rows derive from it
("V3 without checkpoint 03 render"), and `checks.json` `renders.ck03_render`. Every other column and key is identical:
counts, study, overlay, controls, checkpoint 03.1 status, input digests (`mismatches: []`, `missing_files: []`). The
private checkpoint 03 render folder keeps changing after F03 (T016 saw 3 renders; this replay saw 8), so the
byte-for-byte replay of those columns is not reproducible by design. The F03 records stay the reference for the
2026-12-16 state. No private value is copied here.
