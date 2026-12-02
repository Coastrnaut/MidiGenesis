# Tasks: MG-582 Round 4 tooling bootstrap

**Input**: Design documents from `specs/582-mg-582-round-4-tooling-bootstrap/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/cli.md, quickstart.md
**Tests**: required (constitution V, spec FR-018); written first, red phase logged.

## Phase 1: Setup

- [X] T001 Bind the feature with the plan fallback of `scripts/speckit_feature.py` (MG-582 not yet in the ledger) and record a preflight note in `.autonomy/evidence/MG-582/preflight.txt` (HEAD, ledger count, state counts)

## Phase 2: Foundational (tests first)

- [X] T002 [P] Write `tests/scripts/test_ledger_extend.py`: extend on a temp copy (581→610, prior canonical equality FR-008, appended field set and defaults FR-006, round4 block FR-009), re-run refused, dry-run writes nothing, duplicate/unordered/missing plan IDs, unknown/later predecessor, missing dependency line, manifest record and header drift (FR-007, FR-010), repository-ledger uncommitted refusal, validator scope rules (FR-005), binding fallback and unknown ID (FR-013), owner review title and evidence index rounds table in both states (FR-016), handoff and final reconciliation on the simulated 610 ledger (FR-014, FR-015)
- [X] T003 [P] Write `tests/scripts/test_round4_migration.py`: live pre-extend pass, archive byte drift, plan entry drift vs owner plan, missing/duplicate/out-of-range Round 4 IDs, manifest drift, mixed ledger states (581+round4, 610 without round4), post-extend tampered historical record, status reset, round4 digest mismatch, Round 4 identity drift, re-appended records, CLI exit codes 0/1/2 (FR-011)
- [X] T004 Run T002/T003 before implementation and save the failing output to `.autonomy/evidence/MG-582/red-phase.log`

## Phase 3: User Story 1 - Round 4 becomes the active plan (P1)

**Independent test**: archive byte comparison; parse of the active plan yields MG-582..MG-610 equal to the owner plan.

- [X] T005 [US1] Copy `autocreator.md` byte for byte to `docs/archive/autocreator-round3.md` (FR-001)
- [X] T006 [US1] Write the Round 4 `autocreator.md`: header, owner decisions, baseline, design principles, cumulative rules in force, gate targets, ID-range table, feature index (29 rows), section 9 entries generated from `docs/round4/round4-plan.md` with em dash headings (FR-002, FR-003)
- [X] T007 [US1] Point `scripts/research_review_check.py` and `tests/scripts/test_research_review_check.py` at the Round 3 archive (FR-017)

## Phase 4: User Story 2 - Safe extend command (P1)

**Independent test**: T002 extend cases on temp copies.

- [X] T008 [US2] `scripts/ledger.py`: four-document `parse_spec`, `declared_total`, scope rule in `validate`, Round 4 `REAL_GATES` (MG-607, MG-608, MG-609), record builder, `extend --round 4` with `--dry-run`, `--baseline-rev`, `--manifest`, `--write-manifest`, `--check-manifest`, atomic save after in-memory validation (FR-004..FR-010)
- [X] T009 [US2] Generate `docs/round4/ledger-append.json` with `ledger.py extend --round 4 --write-manifest` and review it (format `midigenesis.round4.ledger_append_provenance`, counts 581/29/610)
- [X] T010 [US2] Update `tests/scripts/test_ledger.py` for the declared-scope rule (ledger ID range assertion valid for 581 or 610 records)

## Phase 5: User Story 3 - Governance green before and after (P1)

**Independent test**: checkers on the live repository; checkers on the simulated extended copy (T002).

- [X] T011 [US3] `scripts/round3_migration_check.py`: three archive plans, `round3` document key, audit first 581 ledger records, later records only with a `round4` block; update `tests/scripts/test_round3_migration.py` (FR-012)
- [X] T012 [US3] `scripts/final_reconcile.py`: Round 3 plan from the archive when present, Round 4 active plan, `round4` scope 610 with four rounds and `spec_dirs.round4`, planned IDs reported without errors (FR-014); add archive-layout cases to `tests/scripts/test_final_reconcile_round3.py`
- [X] T013 [P] [US3] `scripts/handoff_check.py`: scope H4/H5 to the Round 3 cumulative count; later records as info (FR-015)
- [X] T014 [P] [US3] `scripts/ledger.py render_owner_review` title by declared round; `scripts/feature_evidence.py` rounds table when `round4` declared (FR-016)
- [X] T015 [US3] Configure the worktree build and run `ctest --preset windows-msvc-release -R "^(governance|docs)\." -j 6`; fix every failure caused by the archive or scope change (FR-017)

## Phase 6: User Story 4 - Spec Kit binding (P2)

- [X] T016 [US4] `scripts/speckit_feature.py` plan fallback (accepts both heading separators; unknown ID exit 2) covered by T002 (FR-013)

## Phase 7: User Story 5 - Prior records provably unchanged (P2)

- [X] T017 [US5] Write `scripts/round4_migration_check.py` (independent parser, pre/post-extend audit, Round 3 allowance reuse, validators) (FR-011)
- [X] T018 [US5] Register `governance.round4_migration`, `governance.round4_migration_negative`, `governance.ledger_extend_negative` in `tests/CMakeLists.txt` (RUN_SERIAL for the suites that run validators over the ledger copy)

## Phase 8: Polish

- [X] T019 [P] Write `docs/round4/migration.md` (activation note, lead command sequence, real-gate defaults)
- [X] T020 Run all checkers and the governance/docs selection; save logs under `.autonomy/evidence/MG-582/` including a simulated extend run on a temp copy (`extend-simulation.log`)
- [X] T021 Scoped commits (no attribution, no push)

## Dependencies

T001 → T002/T003 → T004 → US1 (T005-T007) → US2 (T008-T010) → US3 (T011-T015) → US4/US5 (T016-T018) → Polish.
T002 and T003 parallel; T013 and T014 parallel.

## Requirement mapping

| Requirement | Tests |
|---|---|
| FR-001..FR-003 | test_round4_migration (archive, plan drift) |
| FR-004..FR-010 | test_ledger_extend, test_ledger |
| FR-011 | test_round4_migration |
| FR-012 | test_round3_migration |
| FR-013 | test_ledger_extend (binding) |
| FR-014 | test_final_reconcile_round3, test_ledger_extend (simulated) |
| FR-015, FR-016 | test_ledger_extend |
| FR-017 | governance/docs CTest selection |

Optional real validation: none (tooling feature). The real ledger write is the lead's step, outside this feature.

## Phase 9: Convergence

- [X] T022 Add a release readiness gate check on the simulated 610-record ledger to tests/scripts/test_ledger_extend.py per SC-003 (partial)
