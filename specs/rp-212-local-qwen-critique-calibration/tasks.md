# Tasks: Local-Qwen critique calibration (RP-212)

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md in `specs/rp-212-local-qwen-critique-calibration/`
**Tests**: synthetic checks of the analysis function only (spec SC-001 needs the statistic computable before the run).
**Rules for every task**: outcome-blind (no run folder, cells file, lane log result field, entry result,
rulings-2026-12-10.md); prune the holdout in any find or grep; no build, binary, token, ctest, provider or LM Studio
call before T6; 0 USD and loopback only after T6; no edit to frozen, registered, product or test files; no commit.

## Phase 1: Setup

- [X] T001 Create `docs/lab/research-review-audit/rp212-qwen-critique-calibration.md` skeleton (title, date EST, status "pre-registered, before T6", outcome-blind statement, sections 1-9)

## Phase 2: Foundational

- [X] T002 Write §1 sources and pins (E47 design, critique_faults.cpp class names, real_validation.cpp kS5aSystem :3270 and call :3579 at 07c7fa0f6 with sha256, catalog entries) and the CLI-refusal finding in `docs/lab/research-review-audit/rp212-qwen-critique-calibration.md`

## Phase 3: User Story 1 - Agreement statistic and protocol fixed before the run (P1)

- [X] T003 [US1] Write §2 design (8 bases x 6 classes x 2 sizes, 104 versions, seeds 1-3, 312 sends) and §3 unit, label, flag rule and class-to-family map in `docs/lab/research-review-audit/rp212-qwen-critique-calibration.md`
- [X] T004 [US1] Write §4 primary statistic and secondaries with the inline analysis function (Cohen's kappa, song-resampling percentile bootstrap 10,000 reps seed 20261210, Wilson 95%, majority rule with "1-1 tie = no flag") and its sha256 in `docs/lab/research-review-audit/rp212-qwen-critique-calibration.md`
- [X] T005 [US1] Run the analysis function on synthetic tables with hand-computable kappa (python -I, scratchpad copy) and record the values in §4.4 of `docs/lab/research-review-audit/rp212-qwen-critique-calibration.md`
- [X] T006 [US1] Write §5 model and runner-path rule (qwen/qwen3.8-27b, temperature 0, 127.0.0.1 only, path A or B by dated amendment, frozen prompt layout) and §6 exclusions in `docs/lab/research-review-audit/rp212-qwen-critique-calibration.md`

## Phase 4: User Story 2 - Fixed planted cases (P1)

- [X] T007 [US2] Write the §7 fixture table template (B1..B8; 96 versions with class, size, planting seed, command, sha256) in `docs/lab/research-review-audit/rp212-qwen-critique-calibration.md`
- [X] T008 [US2] Write engineering asks E1..E5 (path A command, facts printer, planting export, max output tokens of S5a, CLI refusal finding) in `specs/rp-212-local-qwen-critique-calibration/handoff.md`
- [ ] T009 [US2] Write the 8 base songs and plant the 96 versions with the released binary; hash all 104 in §7 (blocked: T6, handoff E3)

## Phase 5: User Story 3 - Calibration table after T6 (P2)

- [X] T010 [US3] Write the §8 calibration table and kappa slots (empty) in `docs/lab/research-review-audit/rp212-qwen-critique-calibration.md`
- [ ] T011 [US3] Record the runner path as a dated amendment, then send 312 prompts on loopback and log each reply (blocked: T6, T009, handoff E1/E2)
- [ ] T012 [US3] Fill §8 with the analysis function of §4; red-team read before release (blocked: T011)

## Phase 6: Polish

- [X] T013 Write `specs/rp-212-local-qwen-critique-calibration/status.md`
- [X] T014 Run quickstart steps 1, 2 and 4

## Dependencies

T001 → T002 → US1 (T003..T006) → US2 (T007, T008 now; T009 after T6) → US3 (T010 now; T011, T012 after T6) → T013, T014.

## Parallel opportunities

T008 (handoff) beside T003..T007; one writer for the record.

## Implementation strategy

MVP = US1 (statistic and protocol hashed before the run). Fixtures, sends and the table after T6.
