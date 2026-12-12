# Tasks: MG-1123 Protected fold after X06 and the legal moves (F43-E)

**Input**: specs/1123-mg-1123-protected-fold-after-x06/ (spec, plan, research, data-model, quickstart)
**Tests**: requested (spec test map). Start: X06; phase C also needs research's verdict and amendment 11 a (FR-001).

## Phase 1: Setup

- [ ] T001 Record in the implement notes the base commit, the X06 and amendment 11 a dates, and the sha256 of `LICENSE`, `docs/licenses/texts/GFDL-1.3.txt`, `docs/licenses/texts/LGPL-3.0.txt` and `docs/licenses/dependencies.json` at the base commit

## Phase 2: Foundational (tests and tools first)

- [ ] T002 Register `governance.r8_locator_rows`, `governance.r8_fold_readers` and `governance.r8_licence_texts` in tests/repo_check/batches/mg-1123-fold.cmake
- [ ] T003 Implement `mg_repo_check locator-rows` in tools/repo_check/checks/locator_rows.cpp: rows `| path | commit (40 hex) | blob (40 hex) | sha256 (64 hex) | new home |` under `## Locator table`, path unique across all tables; one `git cat-file --batch` child; fail (never skip) when a commit or blob is absent (FR-014); `--self-test` plants a wrong sha256 and a missing blob
- [ ] T004 [P] Implement `mg_repo_check fold-readers` in tools/repo_check/checks/fold_readers.cpp: wave list (header `# wave <n> <area>`, one path per line, no path containing `holdout`), exact-string search over src, include, tools, tests, cmake, scripts, .github, CMakeLists.txt, CMakePresets.json; allow file for locator tables and frozen test-input copies (`tests/repo_check/r6-281/**`)
- [ ] T005 Run `governance.r8_locator_rows` (empty table plus self-test) -> pass before any fold (FR-002)

## Phase 3: User Story 3 - Legal moves (P1, one commit; needs no fold wave)

- [ ] T006 [US3] Fold the two texts into docs/licenses/THIRD_PARTY_NOTICES.md as `<!-- BEGIN LICENSE TEXT <name> sha256=<hex> -->` ... `<!-- END LICENSE TEXT <name> -->` blocks with exact LF bytes; remove docs/licenses/texts/
- [ ] T007 [US3] Update cmake/MidiGenesisInstall.cmake: the fallback extracts the block, checks its sha256 (configure fails on mismatch) and installs it under the original file name; update the comment in .github/workflows/macos-ci.yml
- [ ] T008 [US3] Move docs/licenses/dependencies.json to resources/licenses/dependencies.json (bytes unchanged); repoint tools/repo_check/checks/sbom.cpp, tools/repo_check/checks/distribution.cpp, tests/cmake/musicxml_xsd_skip_reason_check.cmake; change the string in src/export/package.cpp to `see resources/licenses/dependencies.json` and update any golden holding it with a reason line
- [ ] T009 [US3] Implement the `governance.r8_licence_texts` check in tools/repo_check/checks/licence_texts.cpp: both blocks hash to T001's values, `LICENSE` sha256 unchanged; add install test `packaging.licence_files`
- [ ] T010 [US3] Run `governance.r8_licence_texts`, `packaging.licence_files`, `governance.sbom*`, `governance.distribution*`, `regression.musicxml_xsd_skip_reason`, `governance.r8_fold_readers` on the legal move list -> pass

## Phase 4: User Story 2 - Readers first (P1)

- [ ] T011 [US2] Build wave lists under specs/1123-mg-1123-protected-fold-after-x06/waves/ from count record 1 rows R04, R08, R09 less R03 registration paths, grouped by area; filter every name list with `grep -iv holdout`
- [ ] T012 [US2] For each wave, repoint or remove readers until `governance.r8_fold_readers` passes; change the ledger tools to read R08 evidence from git objects at the recorded commit (tools/ledger)

## Phase 5: User Story 1 - Fold with locator rows (P1)

- [ ] T013 [US1] Per wave: write locator rows in MG-1100's engineering manual history section (research rows in the paper README's RC1 closeout section); `git mv` the 24 E17 variants and `manifest.sha256` to tests/fixtures/r6/e17-transition-variants/ and re-verify the manifest; `git rm` the rest
- [ ] T014 [US1] Per wave run `governance.r8_locator_rows`, `governance.r8_fold_readers`, the pins-manifest and holdout-seal tests and `mg_ledger registration-unchanged` -> pass; on failure revert the wave commit (FR-015)

## Phase 6: User Story 4 - Signed and counted waves (P2)

- [ ] T015 [US4] Before each wave record the owner's approval per path (path, words verbatim, time EST, session) in the implement notes; drop unapproved, live-pinned or still-read paths from the wave
- [ ] T016 [US4] After each wave lands through a batch gate write a new count record on the wave commit (MG-1126 count tool); never edit record 1; create no archive tag unless the owner authorizes it separately

## Phase 7: Polish

- [ ] T017 Targeted tests: the three new tests, `^(governance|docs)\.`, tests/repo_check suite, packaging tests; report folded, stayed and remaining paths per rule

## Dependencies

T001 -> T002 -> T003, T004 [P] -> T005 -> US3 (T006-T010, independent of waves) and, after FR-001's conditions, per wave: US4 T015 -> US2 (T011-T012) -> US1 (T013-T014) -> T016 -> T017.

## Parallel example

T003 and T004 are different files. US3 can land before the first fold wave.

## Implementation strategy

MVP: the verifier (T003, T005) and the legal moves (US3). Then fold waves smallest first (R04 freeze records and contracts), with readers and approvals before each.
