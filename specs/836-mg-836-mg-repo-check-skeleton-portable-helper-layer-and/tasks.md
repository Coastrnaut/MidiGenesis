# Tasks: mg_repo_check skeleton, portable helper layer and the first three checks (MG-836, R6-260)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cli.md, quickstart.md
**Tests**: required (test-first). Named tests: governance.active_scope, governance.edit_paths, docs.artwork,
governance.r6_repo_check_helpers, governance.r6_repo_check_batch_parity (plus the kept negative tests
governance.active_scope_negative and governance.edit_paths_negative).
**Build**: Release only, `-j 8` at below-normal priority; no Debug; no core preset in the slot (B6, the gate covers it).

## Phase 1: Setup

- [ ] T001 Record the before list: `ctest --preset windows-msvc-release -N` names (sorted) of the slot at main 3f9fc896 into the scratch file used for `.autonomy/evidence/MG-836/ctest-names.diff`
- [ ] T002 Create tools/CMakeLists.txt (add_subdirectory(repo_check)) and tools/repo_check/CMakeLists.txt (mg_repo_check executable from main.cpp, helpers/*.cpp and a sorted glob of checks/*.cpp; links mg_core only; mg_apply_flags; not installed); add `include(MidiGenesisRepoCheck)` and `add_subdirectory(tools)` (when MIDIGENESIS_BUILD_TESTS) to CMakeLists.txt before tests
- [ ] T003 Create cmake/MidiGenesisRepoCheck.cmake: `mg_add_repo_check(NAME <ctest name> CHECK <subcommand> [ARGS ...] [WILL_FAIL] [FIXTURE <dir>] [PASS_REGULAR_EXPRESSION <rx>])`, TIMEOUT 300, global registration property, deferred write of `<build>/repo_check/registrations.txt` (`<name>\t<check>` per line)
- [ ] T004 Create cmake/RepoCheckDriver.cmake (`cmake -P`): optional `git -c core.quotepath=off ls-files -z --cached --others --exclude-standard` into the per-test list file through execute_process, then run mg_repo_check with output passed through; non-zero exit -> message(FATAL_ERROR); no cmd or powershell
- [ ] T005 Create tests/repo_check/CMakeLists.txt (area list; includes tests/repo_check/batches/*.cmake sorted) and include it from tests/CMakeLists.txt

## Phase 2: Foundational (blocking)

- [ ] T006 Create tools/repo_check/repo_check.h: Context (root, optional files list, args), Check registration (name, summary, run, selfTest; duplicate name refused with exit 2), Cases recorder, helper declarations
- [ ] T007 Create tools/repo_check/helpers/registry.cpp and tools/repo_check/main.cpp: `list`, `self-test`, `<subcommand> [--root] [--files] [--self-test] [args]`, exit 2 with the subcommand list on usage errors
- [ ] T008 [P] Create tools/repo_check/helpers/paths.cpp: root discovery (walk up to CMakePresets.json), UTF-8 path conversion, Python-compatible `suffix` and `splitlines`
- [ ] T009 [P] Create tools/repo_check/helpers/files.cpp: file list from a NUL/newline list file (existing files only, sorted, unique) or the pruned walk (`.git`, `node_modules`, `__pycache__`, `.venv`, `venv`, `.vs`, `.mypy_cache`, `.pytest_cache` anywhere; `build`, `out`, `.claude` at the top); text reading with exit-2 error
- [ ] T010 [P] Create tools/repo_check/helpers/report.cpp: defect reporter (`DEFECT <file>:<line> <text>`, exit 0/1)

## Phase 3: User Story 2 - Shared, tested helpers (P1)

**Goal**: tested helpers for every later batch. **Independent test**: `ctest -R "^governance\.r6_repo_check_helpers$"`.

- [ ] T011 [US2] Write the helper self-test cases first in tools/repo_check/helpers/selftest.cpp (root from a nested folder and no-root case; links, code spans/fences, anchors with duplicates and punctuation, explicit anchors, table rows from a fixture page; planted broken file link and broken anchor reported with their line and valid links not reported; list file filtering and sorting; pruned walk; reporter exit codes; JSON read and malformed JSON) and register `governance.r6_repo_check_helpers` (`mg_repo_check self-test`, pass rx `repo_check self-test: OK`) in tests/repo_check/CMakeLists.txt; build and see it fail
- [ ] T012 [US2] Implement tools/repo_check/helpers/markdown.cpp (links with lines outside code, GitHub-style heading anchors, `<a id>` anchors, table rows, broken-link finder) and JSON reading through include/midigenesis/core/json.h until governance.r6_repo_check_helpers passes

## Phase 4: User Story 1 - Ported checks keep names and verdicts (P1)

**Goal**: three checks as subcommands under their CTest names with equal verdicts. **Independent test**:
`ctest -R "^(governance\.active_scope|governance\.edit_paths|docs\.artwork)"` and the parity record.

- [ ] T013 [P] [US1] Create tools/repo_check/data/removed-model-terms.txt (the MG-138 term list, one per line, same order as scripts/scope_check.py)
- [ ] T014 [P] [US1] Write the active-scope planted cases first (`--self-test`: clean tree, term in source, header, JSON data, user guide, excluded/allowlisted paths pass, generic `tokenize(` passes; terms read from the data file, never literal) in tools/repo_check/checks/active_scope.cpp, then implement the check (same dirs, files, suffixes, exclusions, allowlist, `SCOPE` lines, summary)
- [ ] T015 [P] [US1] Write the edit-paths planted cases first (clean `edit_paths_check: OK (2 paths, 2 change kinds)`, missing file, missing symbol, unknown operation, uncovered change kind) in tools/repo_check/checks/edit_paths.cpp, then implement the check (same `ERROR` texts)
- [ ] T016 [P] [US1] Write the artwork planted cases first (clean, image under src, extra icon, missing icon, foreign paint, wrong view box, missing title, link) in tools/repo_check/checks/artwork.cpp, then implement the check (same `ERROR <rule>:` texts and summary)
- [ ] T017 [US1] Build mg_repo_check; run a parity driver (evidence only, .autonomy/evidence/MG-836/parity_run.py) that runs each old Python file and the new subcommand on the current tree and on every planted case of the old harnesses (and the new artwork cases); write .autonomy/evidence/MG-836/parity.md and tests/repo_check/parity/r6-260.json (exit codes, defect counts, defect-line sha256; native entries for self-test and batch-parity); all cases equal
- [ ] T018 [US1] Switch commit: create tests/repo_check/batches/r6-260.cmake (governance.active_scope; governance.active_scope_negative `--self-test`; governance.edit_paths pass rx `edit_paths_check: OK`; governance.edit_paths_negative `--self-test`; docs.artwork pass rx `artwork check: [0-9]+ source files scanned, 16 original icons, 0 defects`); remove the Python registrations from tests/governance/CMakeLists.txt and tests/shell.cmake; delete scripts/scope_check.py, scripts/edit_paths_check.py, scripts/artwork_check.py, tests/scripts/test_scope_check.py, tests/scripts/test_edit_paths_check.py; point scripts/docs_check.py and tests/scripts/test_docs_check.py at the term data file; teach scripts/guide_facts_check.py, scripts/threat_check.py and scripts/round3_guides_check.py `mg_add_repo_check(NAME ...)` and tests/repo_check/**/*.cmake; update docs/guides/developer-architecture.md and docs/architecture/adr/0008-workspace-single-authority.md (the guide also states the FR-014 rule: a new repository check is a `mg_repo_check` subcommand, `scripts/r6/**` excepted)
- [ ] T019 [US1] Re-configure; write the after list and .autonomy/evidence/MG-836/ctest-names.diff (only the two new names added)

## Phase 5: User Story 3 - Batch parity against registrations (P2)

**Goal**: a standing check for all batches. **Independent test**: `ctest -R "^governance\.r6_repo_check_batch_parity$"`.

- [ ] T020 [US3] Write the batch-parity planted cases first (clean; registered test without record; record test not registered; unequal verdicts; replaced file still present; test in two records) in tools/repo_check/checks/batch_parity.cpp and register `governance.r6_repo_check_batch_parity` (`batch-parity --registrations <build>/repo_check/registrations.txt`, pass rx `batch parity: OK`) in tests/repo_check/CMakeLists.txt
- [ ] T021 [US3] Implement the batch-parity check until its planted cases and the live test pass

## Phase 6: Polish and evidence

- [ ] T022 Portability scan: grep tools/repo_check, cmake/MidiGenesisRepoCheck.cmake and cmake/RepoCheckDriver.cmake for `windows.h`, `objbase.h`, `comdef.h`, `cmd`, `powershell`, `system(`, `popen`, `CreateProcess` (expect none); record in .autonomy/evidence/MG-836/portability.log
- [ ] T023 Test-count check: `ctest --preset windows-msvc-release -N -R "^(governance\.active_scope|governance\.edit_paths|docs\.artwork|governance\.r6_repo_check_helpers|governance\.r6_repo_check_batch_parity)"` reports the five named tests (prefix regex also lists the two kept `_negative` tests; record both counts)
- [ ] T024 Run the named tests and `ctest --preset windows-msvc-release -R "^(governance|docs)\." -j 8`; core-release build and tests: skipped (B6, the gate covers them)
- [ ] T025 Merge main (committed at once), Release build, full `ctest --preset windows-msvc-release -j 8` at below-normal priority; rerun load timeouts alone
- [ ] T026 Write .autonomy/evidence/MG-836/ (commands, exit codes, log sha256, revision) and confirm `grep -c "\- \[ \]" checklists/*.md` prints 0; P9 report

## Dependencies

Setup -> Foundational -> US2 (helpers) -> US1 (ports; uses helpers) -> US3 (reads the US1 parity record) -> Polish.
T014, T015, T016 are on disjoint files ([P]). T017 needs T013-T016; T018 needs T017; T020 needs T018 (registrations).

## Implementation strategy

MVP: Setup + Foundational + US2 + US1 (checks ported with parity). US3 then guards later batches.
