# Tasks: Convert the workspace oracles and checks (MG-967)

**Input**: `specs/967-mg-967-convert-workspace-oracles/` (spec, plan, research, data-model, contracts/conversions.md, quickstart)
**Base**: MG-966 on the same branch. **Can start before MG-966 is implemented**: T001-T004 (reading the old harnesses,
writing assertion maps and mutation case designs; no build). **Wait on MG-966 T003-T018** (helper, harness library,
mutation driver): T005 onward.

Evidence folder: `specs/967-mg-967-convert-workspace-oracles/evidence/`. One commit per conversion: new test +
registration + evidence + deletion of the old .py + its line removed from the pending list in
tools/repo_check/checks/no_python_tooling.cpp + its program key removed from the `python-checks` entry of
tests/r6/end_user_paths/honesty-reasons.json (`governance.r6_test_honesty` treats a key with no test as a defect);
`timeline_readonly_check.cmake` is added to the `cmake-scripts` entry in T006 (pass-pattern test). Serialized with
MG-968/969.

## Phase 1: Setup (no MG-966 dependency)

- [X] T001 `git merge main` and commit at once; record main's sha in evidence/README-base.txt (one line)
- [X] T002 [P] Read the six convertible harnesses and write evidence/<stem>.assertion-map.md for each (header `old: tests/scripts/<stem>.py assertions: <n> new: <new path>` and `guard: old=<cond> new=<cond>`; one row per site under research R6; floors from spec FR-001: schema 93, envelope 6, reconcile 10, ws_cli 24, timeline 6, baseline 7; group names per behaviour)
- [X] T003 [P] Write evidence/<stem>.mutation-cases.txt designs for the six (baseline; every planted case: schema negative fixtures in tests/fixtures/workspace/schema, timeline's 8 forbidden and 3 allowed sample lines, baseline tool's changed song hash and metric, reconcile's `round5-handoff --self-test`; one `<group>-inv-<n>` case per group via planted input or a test-only stand-in)
- [X] T004 Write evidence/retained.md naming test_workspace_sqlite_oracle.py and test_workspace_fault_oracle.py as retained under D2 with the reason (independence from Qt's SQLite build) and the decision owner (research, at merge review)

## Phase 2: Foundational (needs MG-966 T003-T018 and a Release build)

- [X] T005 Build Release through the build token; take `props-snapshot` of the eight names from main's build into evidence/properties-main.txt (REGEX from spec SC-001)

## Phase 3: User Story 1 + 2 - conversions keep names, verdicts and independence (P1)

Order: smallest first. Each task ends with its commit (US3 rule).

- [X] T006 [US1] timeline: tests/scripts/timeline_readonly_check.cmake (regex scan of include/midigenesis/timeline/*.h and src/timeline/*.cpp, MG_CORE_MODULES from src/CMakeLists.txt, planted self-test strings first, prints `timeline readonly: OK (<n> files)`); register in tests/timeline.cmake via mg_r7_converted_test (SCRIPT form) with `add_test(NAME core.timeline_readonly COMMAND ${CMAKE_COMMAND} -DROOT=${PROJECT_SOURCE_DIR} -P ...)`, PASS_REGULAR_EXPRESSION `timeline readonly: OK`, TIMEOUT 60; mutation run with the .py present; map-lint; delete tests/scripts/timeline_readonly_check.py
- [X] T007 [US1] baseline: tests/scripts/test_baseline_tool.cmake (skip line and exit 0 when MG_BASELINE_TOOL unset; copy round1-baseline.json and docs/catalog/fixtures.json to a temp root; unchanged copy exits 0; `string(JSON SET)` songs[3].midi_sha256 to 64 zeros and songs[5] metric flip; exit 1 with `DIFF songs[3].midi_sha256` and `DIFF songs[5].metrics.<id>`); register in tests/catalog/CMakeLists.txt keeping name benchmark.round1_tool_mutation and ENVIRONMENT MG_BASELINE_TOOL/MG_BASELINE_TOOL_PROGRAM, no PASS expression (exit status as on main); evidence; delete test_baseline_tool.py
- [X] T008 [US2] envelope: tests/scripts/test_workspace_envelope.cpp (program workspace_envelope_oracle on mg_core_tests; runs the dump check, recomputes component names with mgh::sha256Hex over `mgblob1 <kind> <size>\0`+bytes, compares the envelope object names with mgh JSON; SUBJECT include/midigenesis/workspace/* and the core sha256 header; ALLOW_LINKS none); register in tests/governance/CMakeLists.txt with the same name and pass line; evidence; delete test_workspace_envelope.py
- [X] T009 [US1] reconcile: tests/scripts/test_reconcile_no_side_effects.cpp (program reconcile_no_side_effects; LINT_BANNED as std::regex over src/mgl/lint.cpp and include/midigenesis/mgl/lint.h; for each of the 5 NATIVE_TOOLS runs of MG_REPO_CHECK_EXE: tags (`git for-each-ref refs/tags`), HEAD and ledger sha256 equal before and after, print `ran <tool>: exit <n>`; new assertion that scripts/ holds no reconcile .py (maps the guard assertions); prints `reconcile no side effects: OK (...)`); register keeping TIMEOUT 600 and ENVIRONMENT MG_REPO_CHECK_EXE; evidence; delete the .py
- [X] T010 [US1] ws CLI: tests/scripts/ws_cli_check.cpp (program ws_cli_check on mg_core_tests; same steps and messages as the old script: non-ASCII create/info/export, lock holder start and stop on every exit path, exit 7 while held, MCP host tool list and grant refusal, noop commit refused, legacy CLI reads export and version, lock released); register in tests/workspace_cli.cmake keeping RUN_SERIAL, ENVIRONMENT PATH/QT_PLUGIN_PATH and `ws_cli_check: OK`; evidence; delete ws_cli_check.py
- [X] T011 [US2] schema (D1): tests/scripts/test_workspace_schema.cpp (program workspace_schema_oracle on mg_qt_tests; QSQLITE in-memory, foreign_keys ON, DDL 0001..0010 split by a test-only splitter checked on a planted script with a quoted semicolon; every old unittest case re-expressed with hand-written SQL and constants; pinned migration hash compared with the constant in src/workspace/schema.cpp read as text); ALLOW_LINKS Qt6::Core Qt6::Sql, SUBJECT_LIBS mg_workspace_qt mg_core; move registration from tests/governance/CMakeLists.txt into tests/qt/CMakeLists.txt with the same name and pass line; map `guard:` line records D1; evidence; delete test_workspace_schema.py

## Phase 4: User Story 3 - removal with proof (P2)

- [X] T012 [US3] After T006-T011: `props-snapshot` of the branch into evidence/properties-branch.txt and `props-compare` against properties-main.txt (only D1's guard differs; record in the map); confirm each deletion commit contains its evidence (`git show --stat`)

## Phase 5 (optional, only if research accepts D2 before this feature's gate)

- [X] T013 [US2] Convert test_workspace_sqlite_oracle.py to tests/scripts/test_workspace_sqlite_oracle.cpp (mg_qt_tests, QSQLITE read-only, hand-written queries; WAL mode, application_id, user_version, integrity_check, foreign_key_check, table set, migration hash, blob content addresses, revision sequences, head chains, fixture counts, durability event) with evidence; delete the .py; update retained.md. Outcome (2026-12-07): research accepted D2 with conditions (a)-(d); condition (b) is not met (the expected migration list is derived from the product DDL files at run time), so the oracle stays Python as recorded in evidence/retained.md; nothing converted
- [X] T014 [US2] Convert test_workspace_fault_oracle.py likewise (canonical table digests excluding `_at` columns and durability.verified events; before/after classification per fault phase) with evidence; delete the .py; update retained.md. Outcome (2026-12-07): condition (c) is not met (faults are injected through the product's test-only statement hook, not at byte level), so the oracle stays Python as recorded in evidence/retained.md; nothing converted

## Phase 6: Polish

- [X] T015 Run the quickstart step 4 regex plus `governance.r7_test_oracle_allowlist`, `governance.r7_tests_no_holdout_names`, `governance.r6_no_python_tooling` and `governance.qt_free_core`; full Release ctest after the final `git merge main` (group-level). Outcome: targeted tests under cycle-time rule 2 (owner 2026-12-07) in place of the full Release run: own 75/75, governance/docs 326/333 then the 7 load failures 7/7 on rerun, touched areas 890/891 then core.r7_stats_validate 1/1 on rerun.
- [X] T016 Update quickstart.md / contracts/conversions.md where the implemented command lines differ (before the gate only)

## Dependencies

- T001-T004: no dependency (start now, doc work). T005+: MG-966 T003-T018 and a Release build.
- T006-T011 sequential (shared CMake files and the pending list); MG-968 and MG-969 deletions edit the same pending
  list, so the group's deletion commits are serialized on the branch; T013-T014 only after a D2 acceptance.
- MG-976..MG-982 later use these conversions as predecessors (group HD/HE).

## Parallel examples

- T002 and T003 per file in parallel (separate evidence files).

## Implementation strategy

MVP: T006 + T007 (cmake -P, no Qt) prove the flow end to end; then the C++ conversions; D2 phase last if ruled.
