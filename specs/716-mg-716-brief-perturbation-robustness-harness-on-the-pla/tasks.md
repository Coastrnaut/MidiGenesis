# Tasks: Brief-perturbation robustness harness on the plan path (MG-716)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/brief-robustness-report.md, quickstart.md
**Tests**: required (test-first): `governance.r6_brief_robustness_selftest`, `cli.r6_brief_robustness`.

## Phase 1: Setup

- [x] T001 Create tests/r6/metamorphic/plan_path/README.md (what the harness measures, arms, comparison rules, default probe, planted defect, how to run)

## Phase 2: Foundational

- [x] T002 Add the `robustness` area skeleton (argparse actions run | check-report | self-test, each exiting 1 "not implemented") to scripts/experiments/validity.py
- [x] T003 Register `governance.r6_brief_robustness_selftest` (`python -I validity.py robustness self-test`, pass `brief robustness self-test: OK`, TIMEOUT 300) in tests/governance/CMakeLists.txt and `cli.r6_brief_robustness` (cmake -P tests/r6/metamorphic/plan_path/robustness_cli.cmake, pass `cli.r6_brief_robustness: OK`, TIMEOUT 900, only when TARGET midigenesis_ws) in tests/cli/CMakeLists.txt; add both to tests/r6/end_user_paths/honesty-reasons.json; confirm both fail before implementation

## Phase 3: User Story 1 - Measure the plan step under paraphrase (P1)

**Goal**: offline arm extraction, comparison and report. **Independent test**: cli.r6_brief_robustness (offline part).

- [x] T004 [US1] Write tests/r6/metamorphic/plan_path/robustness_cli.cmake: Qt bin on PATH from Qt6_DIR, run `robustness run --briefs main-01,main-08 --mock-briefs main-01`, run it twice and require byte-identical reports (SC-004), run `check-report`, require the summary line and print `cli.r6_brief_robustness: OK`
- [x] T005 [US1] Implement extraction in scripts/experiments/validity.py: prose-only brief file `{"schema": "mg.composer.brief/1", "prompt": text}`, `studio song create --until generate --input tests/fixtures/r6/main/songs/main-01.mgl --seed 20261203 --clock <distinct> --plan-out --overwrite --json`, parse TEMPO, METER, KEY, SECTION lines and `result.genre.used`; non-zero exit = parse failure with `error.code`; `result.review.restored` not empty = harness failure
- [x] T006 [US1] Implement the default probe ("A song.") and the comparison per Clarifications Q3 (exact tempo, metre, section count, section names; key by pitch class and mode; length within one bar; genre by catalog id) with target checks match | silent_default | miss | not_stated in scripts/experiments/validity.py
- [x] T007 [US1] Implement the report `mg.r6.brief_robustness/1` (arms, defaults, paraphrase_set files sha256, totals per field and per template, pairs sorted by id; sorted keys, LF, no times or absolute paths) and the summary line in scripts/experiments/validity.py

## Phase 4: User Story 2 - Planted parser defect (P1)

**Goal**: self-test finds exactly the planted flips. **Independent test**: governance.r6_brief_robustness_selftest.

- [x] T008 [US2] Write tests/r6/metamorphic/plan_path/selftest.json (`mg.r6.brief_robustness.selftest/1`, planted_template `syn_tempo_words`, planted_tempo 120, expected_tempo_flips: sorted ids of paraphrases that applied it, state a tempo and whose tempo target is not 120)
- [x] T009 [US2] Implement `robustness self-test` in scripts/experiments/validity.py: perfect extractions from the frozen targets, planted run (tempo flips equal expected ids exactly, missed and extra ids named), control run (0 tempo flips), broken-comparator run must be reported, expected ids recomputed from the set equal the fixture

## Phase 5: User Story 3 - Mock results labelled (P2)

**Goal**: labelled mock pipeline check. **Independent test**: cli.r6_brief_robustness (mock part, check-report).

- [x] T010 [US3] Implement the mock arm in scripts/experiments/validity.py: project via `midigenesis_ws import <song> --into <dir>`, `studio consent record --scope mock --i-agree`, `studio budget set --session studio --max-requests N`, `mg.mock_script` with authored reply `{"mgl": <offline plan MGL>}`, rows labelled `mock`, `is_model_result` false, never in offline totals
- [x] T011 [US3] Implement `check-report` in scripts/experiments/validity.py (label equals arm, arm in {offline, mock}, mock rows is_mock true and is_model_result false, unique sorted ids) and extend self-test with a planted unlabelled mock row that must be caught

## Phase 6: Polish

- [x] T012 Regenerate pins (`cmake -DREASON=... -DCLASS=pins -P cmake/goldens_update.cmake`) for the new files
- [x] T013 Test-count check: `ctest --preset agent-ninja-release -N -R "^(cli\.r6_brief_robustness|governance\.r6_brief_robustness_selftest)$"` gives Total Tests: 2; run both
- [x] T014 Write evidence under .autonomy/evidence/MG-716/ (command, exit code, log sha256, revision); confirm `grep -c "\- \[ \]" checklists/*.md` is 0

## Dependencies

Phase 1-2 before stories; US1 before US3 (mock replies reuse the offline plan); US2 independent of the binary (after T002). Core-release build is not run by agents (CLAUDE.md B6); the gate builds it.

## Parallel examples

T008 and T004 touch different files and can be written in parallel.

## Implementation strategy

MVP = US1 + US2 (both P1); US3 completes the named cli test.
