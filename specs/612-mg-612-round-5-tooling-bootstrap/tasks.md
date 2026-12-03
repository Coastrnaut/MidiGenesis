# Tasks: MG-612 Round 5 tooling bootstrap

**Input**: Design documents from `specs/612-mg-612-round-5-tooling-bootstrap/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/cli.md, quickstart.md
**Tests**: required (constitution V, spec FR-015); written first, red phase logged.

## Phase 1: Setup

- [X] T001 Bind the feature with `scripts/speckit_feature.py` (MG-612 bound from `docs/round5/round5-plan.md`) and record a preflight note in `.autonomy/evidence/MG-612/preflight.txt` (HEAD, ledger count 611, state counts, autocreator.md blob at 9c033419 and HEAD, pre-existing binary-dependent failures in the slot)

## Phase 2: Foundational (tests first)

- [X] T002 [P] Write `tests/scripts/test_ledger_extend_round5.py`: CLI extend on a temp copy (611→643, prior canonical equality FR-008, field set, MG-642 gate, predecessors chain from MG-611, `round5` block fields FR-006), re-run refused, dry-run writes nothing, refusal writes nothing, round 6 exits 2, manifest check/write; pure refusals (round5 block, Round 5 record present, prior incomplete/out of order, `round4` missing, duplicate/missing/out-of-order IDs, unknown/later predecessor, missing dependency line, manifest record/header drift FR-007); validator scope (611+round5 fails, 643 without round5 fails, declared total 643 FR-005); `amend-round4` refused after round5 (FR-007a); binding MG-613 (FR-014); owner review titles 1–4/1–5, evidence index rows, handoff, release readiness and final reconciliation in both states (FR-011..FR-014)
- [X] T003 [P] Write `tests/scripts/test_round5_migration.py`: live pre-extend pass, archive byte drift and CRLF acceptance, active entry/prompt drift vs owner plan, missing/duplicate/out-of-range Round 5 IDs, index row missing, manifest drift/header/not pending, mixed ledger states (611+round5, partial append, missing round4), post-extend pass, missing baseline, digest mismatch, tampered historical record, status reset, annotation allowed, re-append, identity drift, progress allowed, block field tamper, count mismatch, CLI exit codes (FR-009)
- [X] T004 Run T002/T003 before implementation and save the failing output to `.autonomy/evidence/MG-612/red-phase.log`

## Phase 3: User Story 1 - Round 5 becomes the active plan (P1)

**Independent test**: archive byte comparison; the active plan's MG-612..MG-643 equal the owner plan.

- [X] T005 [US1] Copy `autocreator.md` byte for byte to `docs/archive/autocreator-round4.md` (FR-001)
- [X] T006 [US1] Write the Round 5 `autocreator.md`: title, revision line, intro (609 pass / 2 blocked of 611 at 9c033419, Round 1..4 archive links), sections 1..6, section 7 entries generated from `docs/round5/round5-plan.md` with em dash headings (FR-002, FR-003)

## Phase 4: User Story 2 - Safe extend command (P1)

**Independent test**: T002 extend cases on temp copies.

- [X] T007 [US2] `scripts/ledger.py`: five-document `plan_docs`, newest-block `declared_total`, owner-review title by newest round, `REAL_GATES["MG-642"]`, per-round `ROUND4`/`ROUND5`/`ROUNDS`, `round_records`, `build_manifest(cfg)`, `plan_extend(cfg)` refusals (`requires` round4, declared total), `cmd_extend` for rounds 4 and 5, `amend-round4` refusal once `round5` exists (FR-004..FR-008, FR-007a)
- [X] T008 [US2] Generate `docs/round5/ledger-append.json` with `ledger.py extend --round 5 --write-manifest` and review it (format `midigenesis.round5.ledger_append_provenance`, counts 611/32/643)

## Phase 5: User Story 3 - Governance green in both states (P1)

**Independent test**: checkers on the live ledger and on the simulated 643-record copy.

- [X] T009 [US3] `scripts/round4_migration_check.py`: fourth plan document = Round 4 archive when present (key `round4`); records after MG-611 set aside when `round5` is declared; update `tests/scripts/test_round4_migration.py` plan key (FR-010)
- [X] T010 [P] [US3] `scripts/final_reconcile.py`: plan4/plan5 resolution, R1 homes, planned IDs from plan4 or plan5, `round5` scope, rounds table with Round 4 capped at MG-611 and round 5, `spec_dirs.round5`, Round 4 summary capped at MG-611, rendering (FR-011)
- [X] T011 [P] [US3] `scripts/handoff_check.py`: Round 4 records bounded by `round5.baseline_count`, later records as info (FR-012)
- [X] T012 [P] [US3] `scripts/feature_evidence.py` round rows end at the next block's baseline; `scripts/release_readiness.py` `round5` area with owner gate MG-642 when declared; `scripts/research_check.py` ROUND5 IDs (FR-013, FR-014)
- [X] T013 [US3] Update `tests/scripts/test_ledger_extend.py` (round 6 unsupported, planned range MG-582..MG-643, Round 4 plan path) and any test pinning the research range

## Phase 6: User Story 4 - Binding (P2)

- [X] T014 [US4] `scripts/speckit_feature.py` docstring notes Round 5; binding covered by T002 (FR-014)

## Phase 7: User Story 5 - Round 5 audit (P2)

- [X] T015 [US5] Write `scripts/round5_migration_check.py` per plan D4 (FR-009)
- [X] T016 [US5] Register `governance.round5_migration`, `governance.round5_migration_negative`, `governance.ledger_extend_round5_negative` in `tests/CMakeLists.txt` (RUN_SERIAL list with the other ledger suites); re-run `cmake --preset windows-msvc`

## Phase 8: Polish

- [X] T017 Write `docs/round5/migration.md` (activation, lead command sequence, audit, MG-642 default) (FR-016)
- [X] T018 Regenerate `docs/release/final-reconciliation.json` and `.md` with `final_reconcile.py write`; confirm `check`
- [X] T019 Simulate the extend on a copy of the live ledger, run validate/round3/round4/round5 audits against it, save `.autonomy/evidence/MG-612/extend-simulation.log`
- [X] T020 Run `ctest --preset windows-msvc-release -R "^(governance|docs)\." -j 16` and save `.autonomy/evidence/MG-612/ctest-governance-docs.log`; note binary-dependent failures as environmental
- [X] T021 Scoped commits on `feat/mg-612-round5-bootstrap` (no ledger, CLAUDE.md, owner review or evidence index edits; no attribution)

## Optional real validation

None: MG-612 has no real-validation sub-gate. MG-642 (declared here) is validated in its own feature after the owner sets a spend cap.

## Dependencies

T001 → T002/T003 → T004 → T005/T006 → T007 → T008 → T009..T016 → T017..T021. US1 and US2 are prerequisites for US3 and US5.

## Parallel examples

- T002 and T003 (different test files).
- T010, T011, T012 (different scripts) after T007.

## Implementation strategy

MVP = US1 + US2 (archive, active plan, extend). Then the round-scoped checkers (US3), the audit (US5) and evidence.
