# Tasks: Locked docs environment

**Input**: Design documents from `specs/1172-mg-1172-locked-docs-environment/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/docs-command.md, quickstart.md

**Parked**: no task starts before rc.2 and the owner's unpark. Tests are the planted lock fixtures the spec requires
(FR-011); they are run by `docs.py check-lock`, never registered in CTest.

## Phase 1: Setup

- [ ] T001 Add `.docs-wheels/` to `.gitignore` and create the folder `manual/_env/` with a short README line in `manual/_env/docs-lock.txt` header comments naming the pinned Python minor (default 3.12)
- [ ] T002 [P] Create the planted lock fixtures in `manual/_env/fixtures/lock/`: `unpinned.txt`, `unhashed.txt`, `hash-mismatch/` (lock plus one wheel whose bytes differ), `unlicensed.txt`, `unreviewed-licence.txt` (FR-011), each with its expected rule in a first-line comment

## Phase 2: Foundational

- [ ] T003 Write `manual/_env/docs-lock.txt` with Sphinx, MyST and Sphinx-Needs and every transitive package, each "exactly one version; at least one hash; package names unique" (data-model.md); no Sphinx-Test-Reports (FR-002)
- [ ] T004 Write `manual/_env/licences.tsv` (`package<TAB>version<TAB>licence<TAB>source<TAB>status<TAB>note`), "one row per lock entry, same version", licences outside the accepted list marked `reviewed` with a note (FR-003)

## Phase 3: User Story 2 - The lock refuses unpinned or unhashed tools (P1)

**Goal**: `check-lock` refuses every planted fixture and passes the real lock. **Independent test**: quickstart steps 1-2.

- [ ] T005 [US2] Implement the `check-lock` step in `manual/_env/docs.py`: rules unpinned, unhashed, hash-mismatch, no-licence-row, orphan-licence-row, unreviewed-licence; output `<file>: <package>: <rule>: <plain message>`; exit 0/1/2; under 10 s (contracts/docs-command.md, FR-004)
- [ ] T006 [US2] Run `python -I manual/_env/docs.py check-lock --lock <fixture>` for each fixture of T002 (for `hash-mismatch/` also pass `--wheels manual/_env/fixtures/lock/hash-mismatch/` so its planted wheel is hashed) and record that each fails with its planted rule; record the real lock passing, in `specs/1172-mg-1172-locked-docs-environment/evidence.md`

## Phase 4: User Story 1 - One command builds the manual from a checkout (P1)

**Goal**: offline build with no compiler. **Independent test**: quickstart steps 3-5.

- [ ] T007 [US1] Implement the `fetch` step in `manual/_env/docs.py`: only prebuilt wheels of the lock, hash-checked, into `.docs-wheels/`; refuses a source-only package (FR-005, edge cases)
- [ ] T008 [US1] Implement the `build` step in `manual/_env/docs.py`: Python major.minor check, private environment in `build/docs-env/`, no-index hash-required install from `.docs-wheels/`, Sphinx run on `manual/` into `build/manual/html/`; stops naming a missing wheel; writes nothing outside `build/docs-env/` and `build/manual/` (FR-005, FR-006, FR-008)
- [ ] T009 [US1] Add `manual/conf.py` holding only Sphinx configuration that loads the MG-1171 metamodel (FR-009)
- [ ] T010 [US1] Run quickstart steps 3-5 (no compiler on the path, network off, missing-wheel case, `git status` clean) and record the results in `specs/1172-mg-1172-locked-docs-environment/evidence.md`

## Phase 5: User Story 3 - Every licence is recorded (P2)

**Goal**: one licence row per locked package. **Independent test**: `unlicensed.txt` fixture fails; real lock passes.

- [ ] T011 [US3] Cross-check `manual/_env/licences.tsv` against the licence file inside each wheel and record any `reviewed` decision note in the same file (FR-003, FR-010)

## Phase 6: Polish and cross-cutting

- [ ] T012 Confirm by search that no CMake file, CTest registration, test preset, gate script or product source names `manual/` or `manual/_env/` (FR-007; the standing test is MG-1173's independence test) and record it in `specs/1172-mg-1172-locked-docs-environment/evidence.md`
- [ ] T013 Confirm `manual/_env/` holds only `conf.py`-style configuration, read-only adapters and `docs.py` (FR-009)

## Dependencies

- T001-T004 before every story. US2 (T005-T006) before US1's build (T008 reuses the lock reader). US3 needs T004 only.
- MG-1171 (metamodel) before T009; MG-1173 takes over the runner proof of SC-001 and SC-004.

## Parallel examples

- T002 beside T003-T004 (different files). T011 beside T007-T008.

## Implementation strategy

MVP is US2 (the lock check) plus T003-T004; then US1's offline build; then US3's licence cross-check.
