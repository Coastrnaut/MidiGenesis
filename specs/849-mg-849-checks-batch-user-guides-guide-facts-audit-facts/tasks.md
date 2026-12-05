# Tasks: Checks batch: user guides (guide facts, audit facts, audit fields, song and album guide)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cli.md, quickstart.md in this folder.
**Tests**: required (preamble S5). Each planted case is written before the rule it guards and must fail against a
stub subcommand that reports no defect; existing suites named as prefixes only stay green.

## Phase 1: Setup

- [X] T001 Record the baseline `ctest --preset windows-msvc-release -N` name list to `.autonomy/evidence/MG-849/ctest-names-before.txt` and the Python outputs of the four scripts (current tree and self-tests) to `out/mg849/` (slot-local, not committed)

## Phase 2: Foundational

- [X] T002 Create the batch list `tests/repo_check/batches/r6-273.cmake` (header comment only) and an empty parity record skeleton `tests/repo_check/parity/r6-273.json` (written for real in T020)

## Phase 3: User Story 1 + 2 per check (P1) - the checks run in C++ and catch every planted defect

Story goal: each subcommand prints the old lines and exit codes on the current tree (US1) and detects every planted
defect (US2). Independent test: the named tests of the check pass under `ctest -R`.

### guide-facts (docs.guide_ai_composer, docs.guide_privacy_security, docs.guide_developer_architecture, docs.guide_facts_negative)

- [X] T003 [US2] Write the planted cases first in `tools/repo_check/checks/guide_facts.cpp`: the 12 common mutations per guide plus the 4 privacy-security and 5 developer-architecture mutations (45 total), each expected to raise a finding of its class; run them against a stub check (no findings) and see them fail
- [X] T004 [US1] Implement the `guide-facts` rules (sections, facts table, file, symbol, test, code, required-code, path, link, adr, claim, secret, wording, threat, retention, dependency, adr-index) with the copied GUIDES table and blanket list in `tools/repo_check/checks/guide_facts.cpp`; `--text FILE` and `--plant DIR` modes for parity
- [X] T005 [US1] Register `docs.guide_ai_composer`, `docs.guide_privacy_security`, `docs.guide_developer_architecture`, `docs.guide_facts_negative` with `mg_add_repo_check` and the old pass expressions in `tests/repo_check/batches/r6-273.cmake` (old registrations in `tests/round3_guides.cmake` removed in the switch commit T021)

### guide-audit-facts (docs.guide_audit_facts, docs.guide_audit_facts_negative)

- [X] T006 [US2] Write the 12 planted cases first in `tools/repo_check/checks/guide_audit_facts.cpp` and see them fail against a stub
- [X] T007 [US1] Implement the 17 F8-02/F8-03 conditions with the same wording in `tools/repo_check/checks/guide_audit_facts.cpp`; `--plant DIR` writes the 12 planted roots
- [X] T008 [US1] Register `docs.guide_audit_facts` and `docs.guide_audit_facts_negative` in `tests/repo_check/batches/r6-273.cmake`

### audit-fields (docs.audit_fields, docs.audit_fields_selftest)

- [X] T009 [US2] Write the six self-test cases first in `tools/repo_check/checks/audit_fields.cpp` (comment names ignored, std::array form, section scoping, equal lists, lacks, does-not-write, no row) and see them fail against a stub
- [X] T010 [US1] Implement `code_lists`, `doc_lists`, `compare` (Python list repr in messages) in `tools/repo_check/checks/audit_fields.cpp`
- [X] T011 [US1] Register `docs.audit_fields` and `docs.audit_fields_selftest` in `tests/repo_check/batches/r6-273.cmake`

### song-album-guide (docs.song_album_guide_mg640, docs.song_album_guide_negative)

- [X] T012 [US2] Write the 11 mutation cases plus synthetic-catalogue cases first in `tools/repo_check/checks/song_album_guide.cpp` and see them fail against a stub
- [X] T013 [US1] Implement catalogue reading (usage parsing, tools/list pages, metric registry, presets), the guide rules, the generated block rendering, `--write`, the `self-test` run mode and `--plant DIR` in `tools/repo_check/checks/song_album_guide.cpp`
- [X] T014 [US1] Write the driver `tests/repo_check/r6-273/song_album_driver.cmake` (tool runs with 120 s timeouts, stdin JSON-RPC files, nextCursor pagination via `string(JSON)`, workspace create, metric write-docs, presets, then the check; tool-not-found and catalogue-unavailable messages with exit 2)
- [X] T015 [US1] Switch `tests/round5_song_album_guide.cmake` to the driver under the same target guard with TIMEOUT 300, the old pass expressions and ENVIRONMENT, and append both names to `MG_REPO_CHECK_REGISTRATIONS`

### build checkpoint

- [X] T016 Re-run `cmake --preset windows-msvc`, build windows-msvc-release (below normal, -j 8) and run the ten named tests plus `docs.guide_facts_negative` and `governance.r6_repo_check_helpers`; commit WIP

## Phase 4: User Story 3 (P1) - parity before deletion

Story goal: parity recorded, scripts deleted in the switch commit, names unchanged. Independent test:
`governance.r6_repo_check_batch_parity` passes and the name diff is empty.

- [X] T017 [US3] Write the throw-away parity runner under `out/mg849/` (not committed): Python mutations vs C++ `--plant` outputs byte-compared; both implementations run on the current tree and every planted input
- [X] T018 [US3] Run parity for guide-facts (3 guides + 45 planted texts) and guide-audit-facts (current + 12 planted roots)
- [X] T019 [US3] Run parity for audit-fields (current, self-test, 4 planted roots) and song-album-guide (current, self-test, 11 planted guides)
- [X] T020 [US3] Write `.autonomy/evidence/MG-849/parity.md` (full lines, paths redacted) and `tests/repo_check/parity/r6-273.json` (exit, defects, digest per case; replaces the four scripts); record the sha256 of the throw-away runner in parity.md
- [X] T021 [US3] Switch commit: delete the four scripts and `tests/round3_guides.cmake`, remove the old registrations from `tests/governance/CMakeLists.txt` (audit fields, guide audit facts, round3_guides include), update the checker command names in `docs/guides/ai-composer.md`, `docs/guides/developer-architecture.md`, `docs/guides/privacy-security.md`, `docs/guides/song-and-album.md`
- [X] T022 [US3] Re-configure, record `.autonomy/evidence/MG-849/ctest-names-after.txt` and the empty `ctest-names.diff`; `git ls-files` lists none of the four scripts

## Phase 5: Polish and evidence

- [ ] T023 Test-count check: `ctest --preset windows-msvc-release -N -R "<section regex>"` gives Total Tests: 10
- [ ] T024 Merge main (committed at once), build Release, run the named tests (`named-tests.log`) and the full Release ctest (`full-release-ctest.log`); core-release skipped (B6, gate covers)
- [ ] T025 Write `.autonomy/evidence/MG-849/summary.md` (command, exit code, log sha256, revision per log); grep committed evidence for user home paths; checklist count 0
- [ ] T026 Final report (P9)

## Dependencies

T001 -> T002 -> (guide-facts T003-T005, guide-audit-facts T006-T008, audit-fields T009-T011, song-album T012-T015;
independent files) -> T016 -> T017-T020 -> T021 -> T022 -> T023-T026.

## Parallel opportunities

The four check files (T003/T004, T006/T007, T009/T010, T012/T013) are disjoint and could be written in parallel; the
batch list edits (T005, T008, T011) touch one file and are sequential.

## Implementation strategy

MVP is the build-independent trio (guide-facts, guide-audit-facts, audit-fields); song-album-guide follows; deletion
only after the parity record of all four.
