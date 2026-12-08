# Feature Specification: Convert the CLI checks and helpers to C++/CTest

**Feature Branch**: `feat/mg-966-969-harness-base` (group HA; spec directory `specs/969-mg-969-convert-cli-checks`)

**Created**: 2026-12-07

**Status**: Draft

**Input**: User description: "MG-969 (Round 7 group HA): Convert tests/scripts/adherence_cli_check.py, album_cli_check.py, analyze_all_check.py, cli_option_check.py, compose_cli_check.py, r6_export_report_check.py, r6_version_json_check.py, midi_info.py and mg_unittest_parallel.py (1,051 lines). The CLI programs are run as subprocesses and checked against hand-written expectations and pinned fixtures. Same CTest names and properties; cli.r6_export_report_every_path and cli.r6_journeys keep passing. T1, T2, T4, OK-line rule, removal with proof; governance.r6_test_honesty reasons kept current. Predecessor MG-966. No provider calls; inputs D/S/P; never the holdout."

Plan of record: `docs/lab/engineering/rounds/round7/round7-plan.md`, MG-969 entry and acceptance item (h); research
acceptance: `docs/lab/paper/v2/equivalence-checklist.md` section 6. Base: MG-966 (same branch).

## Clarifications

### Session 2026-12-07

Autonomous run: each answer is a reversible lead default.

- Q: Is `mg_unittest_parallel.py`, which nothing runs today, converted or removed? → A: Removed with a proof file (zero callers in the configured test list and in tests/, cmake/, tools/ and scripts/); converting a helper with no caller would add untested code, and T4 covers only harnesses that run retained Python.
- Q: What does the converted metre reader print, and when? → A: The same two lines as today (`timesig=<metre>` first, then the information line), both written only after every track was read; a file that cannot be read prints an `error:` line and exits 1.
- Q: How is the honesty reason of the metre tests kept once the program key becomes the test runner? → A: The `midi-info` entry of honesty-reasons.json changes from a `programs` key to a `match` on the test names `cli\.generate_profile_metre_.*_check`, keeping its reason text with the file name updated.
- Q: Which guard do the metre tests get without Python? → A: The whole metre block (three generate tests and three checks) loses the `Python3_EXECUTABLE` guard; old guard `Python3_EXECUTABLE`, new guard `none`, recorded on the map's `guard:` line.
- Q: How does `cli.r6_export_report` keep its self-check that a removed golden item is detected? → A: The converted check removes each golden item in memory on its own reading of the golden file and requires the comparison to fail naming it; no modified copy is committed, and `--write-golden` stays a developer mode CTest never runs.

## User Scenarios & Testing *(mandatory)*

Users: maintainers of the command lines (`midigenesis`, `midigenesis_ws`), the gating lead (unchanged test names and
regexes) and the research reviewer (conversion evidence).

### User Story 1 - The legacy CLI checks keep their verdicts without Python (Priority: P1)

The checks of the legacy command line (adherence, `analyze --all`, the export report, `--version --json`, the option
tables of the legacy commands and the metre of `generate --preset`) run the real `midigenesis` program and judge its
output against hand-written expectations and pinned fixtures, exactly as today, but no longer need a Python interpreter.

**Why this priority**: these checks guard product routes named in the research mismatch list (items 10, 11a, 13) and
the build provenance of every run of record.

**Independent Test**: `cli.adherence`, `cli.analyze_all_metrics`, `cli.r6_export_report`, `cli.r6_version_json`,
`cli.option_needs_value`, `cli.unknown_option` and the three `cli.generate_profile_metre_*_check` tests pass with their
current pass lines.

**Acceptance Scenarios**:

1. **Given** the converted checks, **When** they run on a build of main's product code, **Then** each prints its current
   pass line (`adherence_cli_check: OK`, `analyze_all_check: OK metrics=<n>`, `r6_export_report_check: OK items=<n>`,
   `r6_version_json_check: OK`, `cli_option_check: OK`, `timesig=<metre>`) with the same counts as the old check.
2. **Given** a planted defect in the program's output (a missing golden item, a wrong metric count, a changed file, a
   JSON field holding a path, a wrong metre), **When** the converted check runs, **Then** it fails and does not print
   its pass line, as the old check does.
3. **Given** `cli.r6_export_report`, **When** it runs, **Then** the golden report
   tests/fixtures/r6_export/planted.export_report.json is byte-unchanged and the self-check "removing any one golden
   item is detected" still runs.

---

### User Story 2 - The workspace CLI checks keep their verdicts (Priority: P1)

The process checks of `midigenesis_ws` (album layer, compose verb, option tables) drive the real workspace program and
its SQLite store and judge the outcome against hand-written expectations and the committed album fixture.

**Why this priority**: they are the only process-level proof of the album and compose verbs and of "nothing written on
a refused option".

**Independent Test**: `workspace.album_cli`, `workspace.ws_compose_cli`, `workspace.cli_option_needs_value` and
`workspace.cli_option_unknown` pass with their current pass lines.

**Acceptance Scenarios**:

1. **Given** the converted album check, **When** it runs, **Then** it performs every step of the old check (create,
   set, add-track x4, sequence preview and apply with a stale-token refusal exit 7, arc check, history, reopen round
   trip, export with manifest SHA-256, overwrite and inside-workspace refusals) and prints `album_cli_check: OK`.
2. **Given** the converted option check in `ws` mode, **When** an option lacks its value or is unknown, **Then** the
   program must exit 2 naming the option, and the check requires that the workspace stays byte-identical.
3. **Given** the converted compose check, **When** it runs, **Then** it requires zero provider calls, a proposal on a
   draft branch and main unchanged, as today.

---

### User Story 3 - Helpers without callers are removed with proof, helpers with callers are converted (Priority: P2)

`midi_info.py` serves the three metre tests and is converted. `mg_unittest_parallel.py` has no caller in any CMake file
or test command today; it is removed with a proof that nothing runs it, and the comments that mention it are reworded.

**Why this priority**: the pending list of `governance.r6_no_python_tooling` must reach zero for tests/scripts.

**Independent Test**: the metre tests pass with the converted reader; the removal proof lists zero callers of
`mg_unittest_parallel.py` in the configured test list and the source tree.

**Acceptance Scenarios**:

1. **Given** a generated 3/4, 6/8 or 4/4 song, **When** the converted metre reader runs, **Then** it prints
   `timesig=<metre>` only after reading every track of the file; a truncated file prints no `timesig=` line.
2. **Given** the removal of `mg_unittest_parallel.py`, **When** the configured test list is searched, **Then** no test
   command names it, and the governance checks pass.

### Edge Cases

- `cli_option_check.py` serves four CTest names (legacy and ws, needs-value and unknown); the converted check keeps the
  same four command lines with the same mode arguments.
- `cli.r6_version_json` uses a git program (from the environment key `MG_GIT` or the search path) and a temporary git
  repository; without git the old check fails with a named message, and the converted check does the same.
- `cli.r6_export_report` has a `--write-golden` developer mode; it stays a developer mode that CTest never runs.
- Removing the Python guard from the metre block also changes the guard of the three `cli.generate_profile_metre_*`
  generate tests in the same block; the change is recorded on the map's `guard:` line.
- `governance.r6_test_honesty` keys reasons by program name: every converted Python program leaves its entry, and a
  reason that no longer matches a test is a defect, so the reasons file is updated in the same change.
- The research tools under docs/lab/eng-support/ that mention `mg_unittest_parallel.py` are research-owned; they are
  reported to research, not edited.
- `cli.r6_version_json` keeps its privacy rule: no value of the version JSON holds a path separator or the user name.
- Windows start failures under load (0xC0000142) are retried by the MG-966 harness only when nothing was printed.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each file MUST be converted as below, keeping CTest name, labels, RUN_SERIAL, TIMEOUT, working directory,
  ENVIRONMENT keys, FIXTURES_REQUIRED, DEPENDS and pass condition equal to main at implement time; only the Python part
  of a skip condition is removed and recorded:

| Old file (lines, provisional assertion floor) | CTest name(s) and pass condition on main | Subject | New form |
|---|---|---|---|
| adherence_cli_check.py (115, 17) | cli.adherence, `adherence_cli_check: OK`, TIMEOUT 300 | `midigenesis adherence` | C++ program |
| album_cli_check.py (171, 42) | workspace.album_cli, `album_cli_check: OK`, RUN_SERIAL, ENVIRONMENT PATH/QT_PLUGIN_PATH | `midigenesis_ws` album verbs | C++ program |
| analyze_all_check.py (76, 13) | cli.analyze_all_metrics, `analyze_all_check: OK metrics=[0-9]+`, FIXTURES_REQUIRED cli_song | `midigenesis analyze --all` against docs/metrics/metric-registry.json | C++ program |
| cli_option_check.py (181, 10) | cli.option_needs_value, cli.unknown_option, workspace.cli_option_needs_value, workspace.cli_option_unknown; `cli_option_check: OK`, TIMEOUT 600 (ws: ENVIRONMENT PATH/QT_PLUGIN_PATH) | option tables of both command lines | C++ program |
| compose_cli_check.py (99, 17) | workspace.ws_compose_cli, `compose_cli_check: OK`, TIMEOUT 600, ENVIRONMENT PATH/QT_PLUGIN_PATH | `midigenesis_ws compose` | C++ program |
| r6_export_report_check.py (121, 13) | cli.r6_export_report, `r6_export_report_check: OK items=[0-9]+` | `midigenesis export` report against the golden report | C++ program |
| r6_version_json_check.py (160, 30) | cli.r6_version_json, `r6_version_json_check: OK`, TIMEOUT 300, ENVIRONMENT (Qt PATH, MG_GIT) | `--version --json` of the three programs, cmake/MidiGenesisBuildProvenance.cmake | C++ program |
| midi_info.py (28, 1) | cli.generate_profile_metre_{jazz_waltz,celtic_jig,synthwave}_check, `timesig=<metre>`, DEPENDS on its generate test | generated SMF file | C++ program with a test-only SMF reader |
| mg_unittest_parallel.py (100, none) | none (no caller) | none | removed with proof |

  The floors are provisional; the exact assertion count of each old file is read from it at implement time and the
  map never has fewer rows.

- **FR-002**: Each converted test MUST register through `mg_r7_converted_test` with its subject and allow-lists and pass
  `governance.r7_test_oracle_allowlist` and `governance.r7_tests_no_holdout_names`; no source includes a product header
  or links a product library; the CLI programs are run only as subprocesses.
- **FR-003**: Expected values MUST come only from hand-written constants (exit codes, messages, option names, metre
  strings, field names) or sha256-pinned fixtures (the golden export report, the album fixture, the metric registry
  export, the planted export project), never from product code; every hash the checks compute uses the test-only
  sha256 and every JSON comparison the test-only JSON reader of MG-966.
- **FR-004**: The metre reader MUST read the whole file with its own test-only SMF reader (never the product SMF code)
  and print `timesig=<metre>` and then the information line only after every track was read; an unreadable file
  prints `error: <reason>` and exits 1.
- **FR-005**: Each converted file MUST have an exact assertion map and a mutation case file (baseline, every planted
  case of the old check, such as the golden-item removal self-check, one planted output defect per check, one inverted
  condition per assertion group) with a mutation log where old and new both fail every mutation case.
- **FR-006**: `mg_unittest_parallel.py` MUST be removed only with a proof file showing zero callers in the configured
  test list (`ctest --show-only=json-v1`) and in tests/, cmake/, tools/ and scripts/; the comments in
  tests/CMakeLists.txt and tests/journeys/r6/journeys.cmake that name it MUST be reworded.
- **FR-007**: The pinned fixtures (tests/fixtures/r6_export/*, tests/fixtures/album/*, docs/metrics/metric-registry.json)
  MUST stay byte-unchanged.
- **FR-008**: Every converted test MUST print its pass line only after a successful verdict, with a planted failing
  case in its mutation set.
- **FR-009**: Each old file MUST be deleted only in the commit that adds its replacement (or its removal proof) and
  evidence, with its line removed from the pending list of `governance.r6_no_python_tooling` and its program name
  removed from tests/r6/end_user_paths/honesty-reasons.json, so `governance.r6_test_honesty` stays green; the metre
  tests' `midi-info` entry becomes a `match` on `cli\.generate_profile_metre_.*_check` with the same reason.
- **FR-010**: `cli.r6_export_report_every_path` and `cli.r6_journeys` MUST keep passing unchanged (only a comment line in
  journeys.cmake changes).
- **FR-011**: No provider call, network connection, registered input or holdout access; mg_core stays Qt-free.

### Key Entities

- **Converted file record**: old file, CTest name(s), subject, new form, guard, evidence files.
- **Removal proof**: the caller search for a helper with no caller (command, scope, zero matches).
- **Honesty reason entry**: the reviewed reason that a pass-pattern test cannot pass after a failure.
- **Planted inputs**: a forwarding stand-in passed in place of the CLI path that applies one named output defect,
  work-folder copies, and in-memory edits of the golden report; modified copies of tracked files are never committed.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: `ctest --preset windows-msvc-release -R "^(cli\.adherence|workspace\.album_cli|cli\.analyze_all_metrics|workspace\.cli_option_.*|cli\.option_needs_value|cli\.unknown_option|workspace\.ws_compose_cli|cli\.r6_export_report|cli\.r6_export_report_every_path|cli\.r6_version_json|cli\.r6_journeys|cli\.generate_profile_metre_.*)$"` passes.
- **SC-002**: The property comparison against main shows 0 differences for the 13 converted names and the 3 metre
  generate tests (guards recorded on the maps' `guard:` lines) and no name added or removed.
- **SC-003**: Every converted check has at least as many assertions as its floor in FR-001 and the same reported counts
  (metrics, items).
- **SC-004**: 9 Python files removed (8 with a replacement, 1 with a removal proof), each with its evidence in the same
  commit; `governance.r6_no_python_tooling` and `governance.r6_test_honesty` pass after each removal.

## Assumptions

- MG-966's harness (subprocess helper, test-only sha256 and JSON reader) and mutation driver are on the branch before
  the first build task of this feature.
- Property snapshots come from main after the group's last `git merge main` (chore C31 baseline).
- Python stays available for the old side of each mutation run until that file's removal commit.
- docs/metrics/metric-registry.json is a committed export guarded by `core.metric_baseline`; for `cli.analyze_all_metrics`
  it is a sha256-pinned reference (recorded before conversion and rechecked after), which T1 allows, and the check never
  calls the product's registry code.
- Deletion edits of the pending list and of honesty-reasons.json are serialized with MG-967 and MG-968 on the branch.
