# Feature Specification: Convert the workspace oracles and checks to C++/CTest

**Feature Branch**: `feat/mg-966-969-harness-base` (group HA; spec directory `specs/967-mg-967-convert-workspace-oracles`)

**Created**: 2026-12-07

**Status**: Draft

**Input**: User description: "MG-967 (Round 7 group HA): Convert the workspace oracles and checks: tests/scripts/test_workspace_schema.py, test_workspace_sqlite_oracle.py, test_workspace_fault_oracle.py, test_workspace_envelope.py, test_reconcile_no_side_effects.py, ws_cli_check.py, timeline_readonly_check.py and test_baseline_tool.py (1,385 lines) to C++ test programs or cmake -P scripts using the MG-966 base. The SQLite and fault oracles read the database with a test-only reader and hand-written queries, never src/workspace code. T1, T2 (same CTest names, labels, RUN_SERIAL, timeout, working directory, skip reason, pass condition), T4, OK-line rule, old harness removed only in the same change with its proof. Predecessor MG-966. Inputs D/S/P only, never the holdout; no provider calls; mg_core Qt-free."

Plan of record: `docs/lab/engineering/rounds/round7/round7-plan.md`, MG-967 entry and acceptance item (h); research
acceptance: `docs/lab/paper/v2/equivalence-checklist.md` section 6. Base: MG-966 (same branch).

## Clarifications

### Session 2026-12-07

Autonomous run: each answer is a reversible lead default.

- Q: Where are the converted tests registered? → A: In the same CMake file and guard block as today, so the working directory (the tests build folder, all these files are include()d) and the surrounding properties stay; only the schema oracle moves from tests/governance/CMakeLists.txt to tests/qt/CMakeLists.txt beside the SQLite oracle, because it needs the Qt test runner (D1).
- Q: What happens to the two adapter oracles if research rules on D2 during or after this feature? → A: Accepted before MG-967's gate: they convert inside MG-967 (the optional phase of tasks.md). Accepted after the gate: they convert under a new id (cycle-time rule 8), never by reopening MG-967. Not accepted: they stay Python as declared T1 exceptions.
- Q: Research ruled on D2 before the gate (accepted with conditions (a)-(d), equivalence checklist 6.1). Do the two adapter oracles convert here? → A: Only where every condition holds. As built, the SQLite oracle derives its expected migrations from the product DDL (condition b) and the fault oracle injects faults through the product's statement hook (condition c), so both stay Python as declared T1 exceptions (evidence/retained.md). Accepted residual risk, named per the ruling: a SQLite defect hiding in both the write and the read path when writer and reader share Qt's SQLite build (relevant to the D1 schema oracle, which runs the DDL on that build).
- Q: Which runner does ws_cli_check's replacement use? → A: mg_core_tests: it only starts executables and reads their output, so it needs no Qt; its registration stays in tests/workspace_cli.cmake inside the Qt block with the same RUN_SERIAL and ENVIRONMENT.
- Q: How does the timeline check keep its self-test? → A: The cmake -P script carries the same 8 forbidden and 3 allowed sample lines as planted strings and requires each verdict before scanning, and reads MG_CORE_MODULES from src/CMakeLists.txt as the old script does.
- Q: How does the reconcile replacement find git? → A: As today, `git` from PATH; no new ENVIRONMENT key is added (T2), and MG_REPO_CHECK_EXE stays the only one.

## User Scenarios & Testing *(mandatory)*

Users: the engineers who run and maintain the workspace tests, the lead who gates batches with the same regexes, and
the research reviewer who checks the conversion evidence at merge.

### User Story 1 - The workspace oracles keep their names and verdicts without Python (Priority: P1)

Each of the eight harnesses is replaced by a C++ test program or a cmake -P script that gives the same verdict on the
same inputs, under the same CTest name and properties, so the governance and gate regexes do not change.

**Why this priority**: these tests guard the workspace store, the revision envelope, the command line and the
benchmark baseline; a lost verdict would weaken every later gate.

**Independent Test**: run the eight CTest names on the branch; each passes; the property comparison against a
snapshot of main shows no difference.

**Acceptance Scenarios**:

1. **Given** the converted tests on the current tree, **When** the eight CTests run, **Then** each passes with the same
   pass line as before (for example `ws_cli_check: OK`, `workspace_schema_oracle: OK`).
2. **Given** the property snapshot of main taken after the last `git merge main`, **When** it is compared with the
   branch, **Then** names, labels, RUN_SERIAL, timeout, working directory, skip condition and pass condition are equal.
3. **Given** the old Python harness and the new test, **When** the mutation driver runs every planted case and one
   inverted condition per assertion group, **Then** both fail on every mutation case and both pass the baseline.

---

### User Story 2 - The oracles stay independent of the code they check (Priority: P1)

The schema, SQLite and fault oracles check the workspace store; the envelope oracle checks the revision hash; none of
them may compute expected values with src/workspace code or the product hashing (T1). The SQLite and fault oracles read
the database with their own hand-written queries; the envelope oracle hashes with the test-only sha256 of MG-966.

**Why this priority**: these are the oracle tests named in T1; independence is what makes them evidence.

**Independent Test**: `governance.r7_test_oracle_allowlist` passes with the eight registrations, each naming its
subject; no converted source includes a workspace header or links a workspace library.

**Acceptance Scenarios**:

1. **Given** the registrations of the converted oracles (schema and envelope; SQLite and fault only if D2 is accepted),
   **When** the allow-list check runs, **Then** each lists its subject (for example `src/workspace` headers and
   `mg_workspace_qt`) and none includes or links it.
2. **Given** the envelope oracle, **When** it recomputes component names, **Then** it uses the test-only sha256 over
   `mgblob1 <kind> <size>\0` plus bytes, never the core sha256.

---

### User Story 3 - Removal only with proof (Priority: P2)

Each old harness is deleted in the same commit that adds its replacement, its assertion map, its mutation log and the
property comparison, and its line is dropped from the pending list of `governance.r6_no_python_tooling`.

**Why this priority**: an early deletion would lose the old side of the mutation run.

**Independent Test**: for each deleted file, the commit that deletes it also adds `evidence/<stem>.assertion-map.md`,
`evidence/<stem>.mutation-log.txt` and the property snapshots.

**Acceptance Scenarios**:

1. **Given** the branch history, **When** a Python harness disappears, **Then** the same commit adds its replacement and
   evidence; `governance.r6_no_python_tooling` passes after the pending-list line is removed.

### Edge Cases

- `test_reconcile_no_side_effects.py` lists no Python tool since MG-867 (TOOLS is empty); its guard mode wraps Python
  tools only. The C++ test keeps the native tool runs, the before/after tag, HEAD and ledger identity checks and the
  static lint-source check; the guard assertions map to one new assertion that no Python reconcile tool exists
  (scripts/ has no reconcile .py), which fails if one appears, so no assertion is dropped.
- `test_baseline_tool.py` skips when MG_BASELINE_TOOL is unset (unittest skip, exit 0); the converted script keeps
  that honesty reason and exit status.
- `test_workspace_schema.py` needs an SQLite engine at test time, which a cmake -P script lacks; a C++ program on the
  Qt test runner uses the Qt SQL driver's engine with hand-written SQL. The registration then needs a Qt build; the old
  guard (`Python3_EXECUTABLE`) and the new guard are recorded in the assertion-map `guard:` line (deviation D1).
- The SQLite and fault oracles were deliberately read with "a different SQLite build than Qt's" (Python's sqlite3).
  A C++ reader in this tree has only Qt's SQLite build, the one the adapter writes with. See FR-007 (deviation D2).
- `ws_cli_check.py` starts a lock holder and the MCP host; its child processes must be stopped on every failure path,
  or a later RUN_SERIAL test finds the workspace locked.
- Non-ASCII paths (ws_cli_check's Unicode case): the C++ subprocess helper must pass wide-character arguments.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each of the eight files MUST be converted as below, keeping CTest name, labels, RUN_SERIAL, TIMEOUT,
  WORKING_DIRECTORY, ENVIRONMENT keys, skip condition and pass condition equal to main at implement time:

| Old file (lines, provisional assertion floor) | CTest name and pass condition on main | Subject | New form |
|---|---|---|---|
| test_workspace_schema.py (488, 93) | governance.workspace_schema_oracle, `workspace_schema_oracle: OK` | src/workspace/schema/*.sql DDL, tests/fixtures/workspace/schema fixtures, schema.cpp hash constant | C++ program, Qt SQL engine, hand-written SQL (D1) |
| test_workspace_sqlite_oracle.py (138, 27) | governance.workspace_sqlite_oracle, `workspace_sqlite_oracle: OK` | mg_workspace_qt adapter via tests/tools/workspace_sqlite_fixture | per FR-007 |
| test_workspace_fault_oracle.py (142, 19) | governance.workspace_fault_oracle, `workspace_fault_oracle: OK` | atomic revision commit via tests/tools/workspace_fault_fixture | per FR-007 |
| test_workspace_envelope.py (67, 6) | governance.workspace_envelope_oracle, `workspace_envelope_oracle: OK` | revision envelope via workspace_envelope_core_check dump | C++ program (mg_core_tests), test-only sha256 |
| test_reconcile_no_side_effects.py (285, 10) | governance.reconcile_no_side_effects, `reconcile no side effects: OK`, TIMEOUT 600, ENVIRONMENT MG_REPO_CHECK_EXE | mg_repo_check round5-handoff and release-readiness; mgl lint sources | C++ program (mg_core_tests) |
| ws_cli_check.py (154, 24) | workspace.ws_cli_process, `ws_cli_check: OK`, RUN_SERIAL, ENVIRONMENT PATH/QT_PLUGIN_PATH | midigenesis_ws, workspace_lock_holder, midigenesis, midigenesis_ws_mcp | C++ program (mg_core_tests; drives executables only) |
| timeline_readonly_check.py (61, 6) | core.timeline_readonly, `timeline readonly: OK`, TIMEOUT 60 | include/midigenesis/timeline and src/timeline sources, MG_CORE_MODULES | cmake -P script |
| test_baseline_tool.py (50, 7) | benchmark.round1_tool_mutation, exit status (unittest), ENVIRONMENT MG_BASELINE_TOOL(_PROGRAM) | baseline_tool check | cmake -P script |

- **FR-002**: Each converted test MUST register through `mg_r7_converted_test` with its subject, include and link
  lists and `OLD_HARNESS`, and MUST pass `governance.r7_test_oracle_allowlist` and `governance.r7_tests_no_holdout_names`.
- **FR-003**: Expected values MUST come only from hand-written constants, sha256-pinned fixtures (the existing
  tests/fixtures/workspace files, byte-unchanged) or the fixture programs' outputs checked by independent computation;
  never from src/workspace code, the core sha256 or the product JSON code.
- **FR-004**: Each file MUST have an assertion map (MG-966 format) with exact rows for every old assertion site; the
  declared count is the exact count found by reading the file and is never below the provisional floor in FR-001.
- **FR-005**: Each file MUST have a mutation case file with the baseline, every planted case of the old harness (the
  schema negative fixtures, the timeline self-test patterns, the baseline tool's changed hash and metric, the fault
  phases) and one inverted condition per assertion group, and a mutation log in which old and new both fail every
  mutation case.
- **FR-006**: Every converted test MUST print its OK line only after a successful verdict, and each MUST have at least
  one planted failing case in its mutation set showing it does not pass silently. `benchmark.round1_tool_mutation`
  keeps its exit-status pass condition (no PASS expression on main) and its skip behaviour.
- **FR-007**: The SQLite and fault oracles MUST read the database only with their own hand-written queries, never
  src/workspace code or mg_workspace_qt. Because the only SQLite build available to C++ tests is the Qt driver's build
  that the adapter itself writes with, these two files MUST be converted with that reader only if research accepts the
  shared engine build at merge review (deviation D2; accepted before this feature's gate: converted here; after it: a
  new id, never a reopen); the lead raises the D2 question in the group's merge request to research and does not wait for it; until then they
  stay Python as declared T1 exceptions, listed with their
  reason in `evidence/retained.md`, keep their CTest names and pass, and the rest of the group is not held back.
- **FR-008**: The old Python harness MUST be deleted only in the commit that adds its replacement and evidence, and its
  line removed from the pending list in tools/repo_check/checks/no_python_tooling.cpp in the same commit.
- **FR-011**: Converted tests MUST stay in their current CMake file and guard block (only the schema oracle moves to
  tests/qt/CMakeLists.txt, D1) and MUST add no ENVIRONMENT key.
- **FR-009**: Child processes started by a converted test MUST be stopped on every exit path (lock holder, MCP host).
- **FR-010**: Nothing in this feature MAY make a provider call, link Qt into mg_core, read registered evaluation inputs
  or touch out/r6-holdout or its backup.

### Key Entities

- **Converted file record**: old file, CTest name, subject, new form, guard, evidence files (assertion map, mutation
  case file and log, property snapshots).
- **Deviation**: D1 (schema oracle guard moves from Python to Qt), D2 (shared SQLite build for the two adapter oracles,
  research decision); each recorded in the evidence folder with its reason.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: `ctest --preset windows-msvc-release -R "^(governance\.workspace_schema_oracle|governance\.workspace_sqlite_oracle|governance\.workspace_fault_oracle|governance\.workspace_envelope_oracle|governance\.reconcile_no_side_effects|workspace\.ws_cli_process|core\.timeline_readonly|benchmark\.round1_tool_mutation)$"`
  passes (the plan entry's regex plus `benchmark.round1_tool_mutation`, the CTest of test_baseline_tool.py).
- **SC-002**: The property comparison of the eight names against main shows 0 differences other than the recorded D1
  guard.
- **SC-003**: Every assertion map has rows equal to its declared count and every mutation log shows 100% of mutation
  cases failing in both old and new.
- **SC-004**: Up to 8 (at least 6, if D2 is not accepted) Python harnesses are removed, each with its evidence in the
  same commit.
- **SC-005**: 0 converted sources include a src/workspace header or link mg_workspace_qt.

## Assumptions

- MG-966's helper, harness library and mutation driver are on the same branch; MG-967 implement starts after MG-966's
  tasks T003-T018 are done.
- The property snapshot is taken from main after the group's last `git merge main`, so chore C31's re-tuning is the
  baseline.
- The provisional floors are counted by one regex over assertion-like calls; the implementing agent reads each file and
  declares the exact count.
- Python stays available for the old side of the mutation runs until each removal commit.
