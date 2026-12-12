# Tasks: Parked plan protection check (MG-1183)

**Input**: specs/1183-mg-1183-parked-plan-protection-check/ (spec.md, plan.md, research.md R1-R6, data-model.md, contracts/parked-plan-check.md, quickstart.md)

**Tests**: requested (FR-007, SC-003): `docs.parked_plan_protected` and `docs.parked_plan_protected_negative`.

**Start condition**: builds and tests only through the build token and test pool, `-j 8` below-normal, own PIDs only. Must land before the first MG-1112..1126 wave list is applied (FR-010). Never delete, move, rename or archive any file; never edit a gated spec folder (FR-008); never read `out/r6-holdout` (FR-011).

## Phase 1: Setup

- [ ] T001 Add `parked-plan` to tests/governance/r8/repo_check_subcommands.txt and tools/repo_check/checks/parked_plan.cpp to the tool's source list
- [ ] T002 Write tests/docs/parked_plan/protected.tsv (`path<TAB>kind<TAB>reason<TAB>feature`, kind in {file, folder, row-set, commit-section, pending-folder}): `3294afcef:docs/lab/engineering/steer.md#11`, `docs/lab/engineering/backlog.md` (row-set DV-01..DV-12), `specs/1099-mg-1099-documentation-consolidation-below-40-docs/amendments/002.md`, the full folder names of MG-1086, 1099, 1100, 1112..1126 (the `mg-1112`..`mg-1126` folders only) and 1183, and `id:MG-NNNN` rows for MG-1171..1182 without folders (FR-001)
- [ ] T003 [P] Write tests/docs/parked_plan/delivery-set.txt (every protected path of T002 plus its own path) and an empty tests/docs/parked_plan/unparked.tsv with its header (`path<TAB>owner words<TAB>time EST<TAB>session`) (FR-005)
- [ ] T004 [P] Create tests/docs/parked_plan/planted/ with three trees: a wave list retiring `docs/lab/engineering/backlog.md`; a tree missing one protected path; a protected.tsv missing a delivery-set entry with no unparked row (FR-007)

## Phase 2: Foundational

- [ ] T005 Implement the readers in tools/repo_check/checks/parked_plan.cpp: protected.tsv, delivery-set.txt, unparked.tsv, wave lists `tests/fixtures/r8_waves/*.tsv` (none yet: zero rows), the MG-1099 disposition list if present, the ledger `phase` field; exit 2 on an unreadable list; plain string steps only (FR-009, FR-011)
- [ ] T006 Register both CTests in tests/docs/parked_plan/parked_plan.cmake, included from tests/CMakeLists.txt; the negative one passes only when each planted tree fails naming its file and row

## Phase 3: User Story 1 - A wave that would delete a parked source is refused (P1)

**Independent test**: planted retire row fails naming wave file, row and protected path; real lists pass.

- [ ] T007 [US1] Implement the wave rule: dispositions `retire`, `merge`, `move`, `archive` (exact words); P touches Q when Q equals P or Q starts with P followed by `/`; other dispositions allowed (FR-002)

## Phase 4: User Story 2 - The parked sources stay present (P1)

**Independent test**: planted tree with a removed protected path fails naming it.

- [ ] T008 [US2] Implement presence: each file/folder path exists in the tracked tree, each folder holds `spec.md`; commit 3294afcef reachable and its steer.md has a line starting `## 11`; backlog.md holds `DV-01..DV-12` or each of DV-01..DV-12 (FR-003)

## Phase 5: User Story 3 - The protected list is plain and complete (P2)

**Independent test**: a parked-phase ledger id missing from the list fails; a removed delivery entry fails.

- [ ] T009 [US3] Implement list growth: every ledger feature whose `phase` starts with `Parked documentation` has its folder or `id:` row; an `id:` row whose folder now exists fails (FR-004); every delivery-set path stays on the list unless unparked.tsv names it (FR-005)

## Phase 6: Polish

- [ ] T010 Record in specs/1183-mg-1183-parked-plan-protection-check/evidence.md: real-tree run (0 findings, protected-source count, run time under 10 s), the three planted failures, and `git diff --name-status` showing only added files plus the include line (SC-001..SC-003, SC-005)
- [ ] T011 Targeted tests through the test pool: `^docs\.parked_plan_protected`, `^(governance|docs)\.` and the repo_check suites

## Dependencies

T001-T004 -> T005-T006 -> US1 (T007), US2 (T008), US3 (T009) in any order (same file, so one at a time) -> Polish.

## Parallel examples

- T003 and T004 beside T002's review.

## Implementation strategy

MVP is US1 plus the planted retire case, since the wave lists are the main risk. US2 and US3 complete the guard before the first wave list lands.
