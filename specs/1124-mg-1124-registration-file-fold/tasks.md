# Tasks: MG-1124 Registration file fold after closeout (F43-E2)

**Input**: specs/1124-mg-1124-registration-file-fold/ (spec, plan, research, data-model, quickstart)
**Tests**: requested (spec test map). Start: X06 and MG-1123's verifier green on main (FR-001).

## Phase 1: Setup

- [ ] T001 Record in the implement notes the pre-fold base commit and the blob ids and sha256 of the 5 files; write byte-identical copies to tests/fixtures/registration/<name>.frozen with tests/fixtures/registration/pins.json and a `tests/fixtures/registration/** -text` line in .gitattributes

## Phase 2: Foundational (tests first)

- [ ] T002 Factor MG-1123's row grammar (`| path | commit (40 hex) | blob (40 hex) | sha256 (64 hex) | new home |` under `## Locator table`) into tools/repo_check/locator.h and tools/repo_check/locator.cpp; compile it into mg_ledger and mg_evidence (tools/ledger/CMakeLists.txt, tools/evidence/CMakeLists.txt)
- [ ] T003 Add `governance.ledger_registration_fold` in tests/ledger/: temporary repos with a folded path and a resolving row (pass), no row (fail), a wrong sha256 (fail), and a row commit that is not an ancestor of the head (fail, FR-009)

## Phase 3: User Story 1 - Registration provable after the fold (P1)

- [ ] T004 [US1] In tools/ledger/repath.cpp `cmdRegistrationUnchanged`, when a base registration path is absent at the head, accept it only if a locator row resolves to the base blob and the row's commit is an ancestor of the head; print `REGISTRATION-FOLDED <path> (locator <commit10>)`; leave `kRegistrationFixed` unchanged
- [ ] T005 [US1] Run `governance.ledger_registration_fold` and the existing ledger repath tests -> pass

## Phase 4: User Story 2 - Readers get the frozen bytes (P1)

- [ ] T006 [P] [US2] Resolve absent registration paths through locator rows in tools/evidence/claims.cpp, tools/evidence/entries.h, tools/evidence/freeze.h and tools/evidence/reproduce.cpp; mirror the rule in scripts/experiments/freeze.py with a few lines of plain parsing
- [ ] T007 [P] [US2] Repoint tests/harness/entry_root.h, tests/r6/album_arc/order_profiles_frozen.cmake and tests/core/CMakeLists.txt to the `.frozen` fixture copies
- [ ] T008 [US2] Add a folded-rules case to tests/evidence/freeze/freeze.cmake (pinned and parity modes); list the comments and the seam diagnostic message in MG-1123's fold-readers allow file with the reason "names the historical contract, resolved by locator row"
- [ ] T009 [US2] Run `evidence.r7_freeze`, `governance.r7_freeze_parity`, the album-arc and seam core tests -> pass with unchanged outputs; check that `scripts/experiments/frozen.json`, `multiplicity_registry.json` and the deviation logs are byte-unchanged

## Phase 5: User Story 3 - One signed wave (P2)

- [ ] T010 [US3] Record the owner's approval for each of the 5 paths (path, words verbatim, time EST, session) in the implement notes
- [ ] T011 [US3] Write the 5 locator rows in MG-1100's engineering manual history section (commit = the last commit that holds the files); `git rm` the 5 files in one wave commit
- [ ] T012 [US3] On the wave commit run `governance.r8_locator_rows`, `governance.r8_fold_readers`, `mg_ledger registration-unchanged --base <pre-fold> --head <wave>` (5 `REGISTRATION-FOLDED` lines, OK) and the batch gate; on failure revert the wave commit (FR-010); on success write a new count record

## Phase 6: Polish

- [ ] T013 Targeted tests: the new and changed tests, `^(governance|docs)\.`, tests/ledger and tests/evidence suites; name lists filtered with `grep -iv holdout`

## Dependencies

T001 -> T002 -> T003 -> US1 (T004-T005) and US2 (T006-T009, T006 and T007 in parallel) -> US3 (T010-T012) -> T013.

## Parallel example

T006 (tools/evidence, freeze.py) and T007 (test readers) touch different files.

## Implementation strategy

MVP: US1 (the registration check) with its planted cases; then readers (US2); the wave (US3) lands last.
