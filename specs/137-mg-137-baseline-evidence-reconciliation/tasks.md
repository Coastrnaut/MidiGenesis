# Tasks: MG-137 Baseline evidence reconciliation

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/baseline-check-cli.md, quickstart.md
**Tests**: required (constitution §V): tests are written and seen failing before the checker exists.

## Phase 1: Setup

- [x] T001 Create `.autonomy/baseline/` directory for the frozen digest and reconciliation data

## Phase 2: Foundational (blocks all stories)

- [x] T002 Write `tests/scripts/test_baseline_check.py` (stdlib unittest) that runs `scripts/baseline_check.py` against temp copies of the ledger/digest/evidence and covers: clean pass, and the 7 mutations — changed state, changed check, removed record, inserted record, altered evidence byte, truncated evidence, deleted evidence — each expecting exit 1 naming the ID or path
- [x] T003 Register `governance.baseline_negative` (T002) in `tests/CMakeLists.txt` next to `governance.ledger_validator`; run it and save the failing output to `.autonomy/evidence/MG-137/red-phase-test.log`

## Phase 3: User Story 1 - Prove the historical record is intact (P1) MVP

**Independent test**: `python -I scripts/baseline_check.py check` exits 0 with 136/136 unchanged; T002 mutations all exit 1.

- [x] T004 [US1] Implement `freeze` in `scripts/baseline_check.py`: canonical JSON (`sort_keys`, compact separators, UTF-8) per record MG-001..MG-136 from `git show <rev>:.autonomy/ledger.json`; refuse to overwrite `.autonomy/baseline/round1-records.json` without `--force`; digest schema "midigenesis.baseline-digest" version 1 with full snapshot id and count 136
- [x] T005 [US1] Implement `check`: exact ID list MG-001..MG-136 (missing/duplicate/inserted fail), digest compare, optional field-by-field snapshot compare (skipped with a note under `--no-git` or when unreadable), digest snapshot id == `ledger.round2.baseline_revision`, evidence verification (`checks[].log`+`log_sha256`, `real_validation.evidence[]`+`sha256`, `evidence[]` paths exist); output lines `HISTORY`, `EVIDENCE-MISSING`, `EVIDENCE-HASH`; exit 0/1/2 per contract
- [x] T006 [US1] Generate the digest once: `python -I scripts/baseline_check.py freeze --snapshot 6de8bf2`
- [x] T007 [US1] Register `governance.baseline_integrity` (`baseline_check.py check`) in `tests/CMakeLists.txt`; T002 and T007 green; check runtime under 30 s (FR-009)

## Phase 4: User Story 2 - Active IDs and owner holds (P1)

**Independent test**: `report --check-stale` exits 0; report lists 165 active IDs and 4 blocked with owner actions.

- [x] T008 [US2] Implement `report` writing `docs/round2-baseline.md` and `.autonomy/baseline/reconciliation.json` (counts by state, blocked with blocker+next_action, superseded MG-069..075 and MG-128 with unchanged states, pending/blocked real-validation sub-gates, active range/count/contiguity, link to `docs/archive/autocreator-round1.md`); deterministic, no timestamps; `--check-stale` compares regenerated text and exits 1 if different
- [x] T009 [US2] Add the stale-report check to `governance.baseline_integrity` (run `report --check-stale` after `check`) and generate the report files

## Phase 5: User Story 3 - Fresh regression (P2)

- [x] T010 [US3] Commit, then run `scripts/run-gates.ps1 -Feature MG-137 -Steps configure,build-debug,test-debug,build-release,test-release,core-configure,core-build,core-test`; record with `ledger.py record MG-137 ... --tests governance.baseline`; confirm no historical record changed (`baseline_check.py check` still green afterwards)

## Phase 6: Polish

- [x] T011 Set MG-137 pass, regenerate `docs/guides/feature-evidence.md`, commit, `git push origin main`

## Dependencies

T001 → T002 → T003 (red) → T004 → T005 → T006 → T007 → T008 → T009 → T010 → T011. US2 depends on US1's checker module; no parallel tasks (single script file).

## Implementation Strategy

MVP = US1 (integrity check in CTest). US2 adds the report; US3 records fresh evidence.

## Phase 7: Convergence

- [x] T012 Add negative tests for a digest whose snapshot id differs from the plan baseline and for a tampered digest value in tests/scripts/test_baseline_check.py per FR-008 (partial)
- [x] T013 Add a negative test proving `report --check-stale` exits 1 for a modified report copy (support a `--root` for report) in tests/scripts/test_baseline_check.py and scripts/baseline_check.py per FR-005 (partial)
- [x] T014 Add a test that `freeze` refuses to overwrite an existing digest without `--force` per FR-008 (partial)
