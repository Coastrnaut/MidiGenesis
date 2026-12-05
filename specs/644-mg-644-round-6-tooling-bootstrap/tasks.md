# Tasks: MG-644 Round 6 tooling bootstrap

**Input**: Design documents from `specs/644-mg-644-round-6-tooling-bootstrap/` (spec.md, plan.md, data-model.md, contracts/cli.md, research.md, quickstart.md)

**Tests**: required (preamble S5, constitution V). Each test task below must fail before the implementation it guards; the red phase is logged in `.autonomy/evidence/MG-644/red-phase.log`.

## Phase 1: Setup

- [x] T001 Record the baseline `ctest --preset windows-msvc-release -R "^(governance|docs)\."` result in .autonomy/evidence/MG-644/baseline-ctest.log

## Phase 2: Foundational

- [x] T002 Make `id_map` and the plan-section header hash LF-normalized text in scripts/round6_bootstrap.py; regenerate docs/lab/engineering/rounds/round6/id-map.json and docs/lab/engineering/rounds/round6/round6-plan.md (FR-013)
- [x] T003 Register governance.ledger_extend_round6 and governance.round6_migration in tests/CMakeLists.txt and re-run `cmake --preset windows-msvc` (configure only)

## Phase 3: User Story 1 - Round 6 becomes the active plan (P1)

**Goal**: archive Round 5, Round 6 active. **Independent test**: governance.round6_migration archive/plan cases.

- [x] T004 [P] [US1] Write tests in tests/scripts/test_round6_migration.py: archive identical and one-byte drift (US1-1, US1-4), CRLF archive accepted, active plan 184 IDs in order, missing/duplicated ID, entry drift from round6-plan.md, round6-plan.md stale against the proposal, index row missing or name drift (US1-2, US1-4), six documents in range and a Round 5 ID in the active plan (US1-3)
- [x] T005 [US1] Write docs/lab/engineering/rounds/archive/autocreator-round5.md from `git cat-file -p 267597a3:autocreator.md` (FR-001)
- [x] T006 [US1] Rewrite docs/lab/engineering/autocreator.md as the Round 6 plan: header, sections 1-5 from docs/lab/round6/round6-plan.md, section 6 index, section 7 = entries of docs/lab/engineering/rounds/round6/round6-plan.md (FR-002)
- [x] T007 [US1] Implement the archive, plan and index audits in scripts/round6_migration_check.py

## Phase 4: User Story 2 - one safe extend command (P1)

**Goal**: `extend --round 6`. **Independent test**: governance.ledger_extend_round6.

- [x] T008 [P] [US2] Write tests in tests/scripts/test_ledger_extend_round6.py: copy 643 -> 827, prior records canonical-identical, 184 pending with notes and earlier predecessors, validate on the copy (US2-1); second run refused (US2-2); missing/duplicate/out-of-order ID, unknown or later predecessor, manifest drift refused without writing (US2-3); ledger without round5 refused (US2-4); `--check-manifest` up to date (US2-5); `--round 7` exit 2; six plan documents; owner review skips the `R6 ` notes (FR-012)
- [x] T009 [US2] Change tests/scripts/test_ledger_extend.py and tests/scripts/test_ledger_extend_round5.py: unsupported-round cases use `--round 7`; test_plan_has_five_documents becomes six documents (FR-008)
- [x] T010 [US2] Implement in scripts/ledger.py: ROUND5_SPEC in plan_docs(), ROUND6 with id_map, ROUNDS[6], id-map notes in round_records ("R6 id: R6-NNN", then "R6 proposal <key>: <value>" in the order speckit_prompts, paper_claims, theme, experiments, evidence_expected, files, kind, cost), owner-review note filter, docstring (FR-003, FR-004, FR-012)
- [x] T011 [US2] Run `python scripts/ledger.py extend --round 6 --write-manifest` to write docs/lab/engineering/rounds/round6/ledger-append.json (FR-005)

## Phase 5: User Story 3 - R6 <-> MG bijection (P1)

- [x] T012 [P] [US3] Add tests to tests/scripts/test_round6_migration.py: id map bijection and equality with the proposal mapping (US3-1), sha mismatch (US3-2), duplicated MG id and missing R6 id (US3-3), manifest notes differ from the id map
- [x] T013 [US3] Implement the id map and manifest audits in scripts/round6_migration_check.py

## Phase 6: User Story 4 - checks green in both ledger states (P1)

- [x] T014 [P] [US4] Add tests to tests/scripts/test_round6_migration.py: pre-extend passes, extended passes with baseline, pre-extend with round6 block fails, tampered historical record and digest mismatch fail (US4-3), retired path, wrong autocreator path and engineering output under docs/lab/round6 fail while the "retired docs/round6/" rule text passes (US4-4), CLI exits 0/1/2, live repository passes
- [x] T014b [P] [US4] Add a test to tests/scripts/test_ledger_extend_round6.py: final reconciliation (scripts/final_reconcile.py) of an extended copy with `round6` widens the scope to MG-001..MG-827, reports round-6 spec directories and no R1 plan error; before the extend MG-644..MG-827 are reported as planned (US4-1, FR-007)
- [x] T015 [US4] Update tests/scripts/test_round5_migration.py for the `round5` document label and add an extended-with-round6 case (US4-2)
- [x] T016 [US4] Implement the ledger audit, path rules, validators and CLI in scripts/round6_migration_check.py (FR-006, FR-014)
- [x] T017 [US4] Scope scripts/round5_migration_check.py (Round 5 archive as fifth document, later records set aside when round6 is declared) and scripts/final_reconcile.py (plan6, ROUND6_FIRST, r5_last, round-6 spec directories, round6 scope) (FR-007)
- [x] T018 [US4] First add a case to tests/scripts/test_research_check.py (MG-700 accepted, MG-828 rejected), then accept MG-644..MG-827 in scripts/research_check.py (FR-009); update the docstring of scripts/speckit_feature.py
- [x] T019 [US4] Replace the two non-canonical `autocreator.md` mentions in docs/lab/engineering/rounds/round6/bootstrap-dry-run.md (FR-014)

## Phase 7: Polish and evidence

- [x] T020 Test-count check: `ctest --preset windows-msvc-release -N -R "^(governance\.|docs\.)"` lists >= 1 test per prefix and includes governance.ledger_extend_round6 and governance.round6_migration
- [x] T021 Run `ctest --preset windows-msvc-release -R "^(governance|docs)\." -j 8` (100% pass) into .autonomy/evidence/MG-644/governance-docs-ctest.log; core-release skipped (research-only kind, B6: the gate covers it)
- [x] T022 Simulated extend on a ledger copy (643 -> 827, validate, round6 and round5 audits on the copy) into .autonomy/evidence/MG-644/simulated-extend.log; owner review of the copy into .autonomy/evidence/MG-644/owner-review.md; live `round6_migration_check.py check` into .autonomy/evidence/MG-644/round6-migration.log
- [x] T023 Write .autonomy/evidence/MG-644/evidence.md (command, exit code, log sha256, revision for each log)
- [x] T024 Confirm `grep -c "\- \[ \]" specs/644-mg-644-round-6-tooling-bootstrap/checklists/*.md` prints 0 for each file; merge main, commit; final report (P9)

## Dependencies

Phase 2 before all stories; US1 (archive and active plan) before US2 T011 (manifest is built from the active plan) and before US4 T017; US3 needs T011. Tests (T004, T008, T012, T014) precede their implementations.

## Parallel examples

T004, T008, T012 and T014 touch two different new test files and can be drafted together; T005/T006 and T010 touch disjoint files.

## Implementation strategy

MVP = US1 + US2 (archive, active plan, extend). Then US3 and US4 audits, then evidence.
