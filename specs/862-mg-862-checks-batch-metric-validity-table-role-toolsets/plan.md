# Implementation Plan: Checks batch: metric validity table, role toolsets doc and DAW report comparers

**Branch**: `feat/mg-862-oracle-consumers` | **Date**: 2026-12-04 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/862-mg-862-checks-batch-metric-validity-table-role-toolsets/spec.md`

## Summary

Port four Python repository checks to `mg_repo_check` subcommands (MG-836 framework), one subcommand per script, same
options where the tests pass them and the same defect wording, and switch their CTest registrations under the same
names: `scripts/metric_validity_table.py` (generator and check) -> `metric-validity-table`,
`scripts/role_toolsets_doc.py` (doc generator) -> `role-toolsets-doc`, `scripts/daw/reaper_report_compare.py` ->
`daw-reaper-reports`, `scripts/daw/ableton_report_compare.py` -> `daw-ableton-reports`. The DAW comparers read MIDI
with the independent C++ SMF reader of MG-861 (`tests/oracles/fileformat/smf.cpp`), not mg_core's reader; once they
are ported, `tests/oracles/smf_reader_independent.py` (kept by MG-861 only for them, its lead decision A1) has no
importer and is deleted too. Parity before deletion is recorded in `.autonomy/evidence/MG-862/parity.md` and
`tests/repo_check/parity/r6-280.json`.

## Technical Context

**Language/Version**: C++20 (standard library plus mg_core's Qt-free JSON reader, as every mg_repo_check check);
CMake 3.25+ script mode for the one tool-running driver
**Primary Dependencies**: mg_repo_check helpers (paths, files, Reporter, TempTree, runCaptured); for the DAW
comparers the independent oracle sources `tests/oracles/fileformat/smf.cpp` and `sha256.cpp` (standard C++ only),
compiled into mg_repo_check
**Storage**: files only: docs/metrics/metric-registry.json, the two generated documents, the committed DAW run
directories under .autonomy/evidence/MG-104 and MG-295
**Testing**: CTest via `mg_add_repo_check` (driver cmake/RepoCheckDriver.cmake) and, for `core.role_toolsets_doc`, a
batch-local `cmake -P` driver that runs `mg_core_tests role_tool_use_check --json` with `execute_process` and passes the
saved JSON to the subcommand (mg_repo_check starts no process); planted cases in each subcommand's `--self-test`
(run by the existing `governance.r6_repo_check_helpers`)
**Target Platform**: the repository's Windows x64 build; the code is portable (no OS-specific calls)
**Project Type**: repository tooling (tools/repo_check, tests/repo_check, test registrations)
**Performance Goals**: each test well inside its timeout (120 s for the metric table as before; 300 s default)
**Constraints**: portable rule (owner, docs/lab/process/scripts-consolidation-plan.md): standard C++20 + CMake/CTest
only; no windows.h, COM, .NET, Win32, `cmd` or `powershell`; programs, timeouts, logs and hashes go through CMake
(`execute_process`, `file(SHA256)`) and CTest (`TIMEOUT`, `PASS_REGULAR_EXPRESSION`); Qt-free; offline; no download;
no src/ code
**Scale/Scope**: 4 subcommands (~1,300 lines C++), 1 header of Python-faithful output helpers, 1 cmake driver,
4 registrations switched, 5 Python files deleted, 0 test names added or removed

## Constitution Check

| Principle | Status |
|-----------|--------|
| I Native Windows toolchain | Pass: MSVC + CMake presets; plain portable C++20. |
| II Local-first, offline, deterministic core | Pass: local files only, no network; deterministic output; mg_core untouched. |
| III Modular engines, safe optional integrations | Pass: test tooling only, never installed. |
| IV Verified MIDI correctness | Pass: the DAW evidence keeps being re-checked by an independent SMF reader. |
| Test-first | Pass: planted self-test cases and the parity run precede each deletion. |
| No attribution | Pass. |

## Design

### Subcommands (contracts/repo-check-subcommands.md)

- `mg_repo_check metric-validity-table [check|write]`: reads `docs/metrics/metric-registry.json` under `--root`;
  `check` (default) validates every card (construct, evidence_status, reference, known_failure_modes, interpretation
  present; status checked / literature-only / unchecked; interpretation `diagnostic, not quality`; checked and
  literature-only cite `docs/lab/paper/`), compares the committed table with a fresh render, then runs the seven
  planted self-checks of the Python script on in-memory copies; prints the problems and
  `metric validity table: FAILED (<n> problem(s))` with exit 1, or
  `metric validity table: OK (<n> metrics, <c> checked, <l> literature-only, <u> unchecked; 7 self-checks detected)`.
  `write` refuses an export with card defects (exit 1) and writes the table bytes. Usage error exit 2.
  `first_difference` truncates each side to 160 code points (UTF-8 aware), as Python slicing does.
- `mg_repo_check role-toolsets-doc check|write --table FILE [--doc PATH]`: FILE is the JSON printed by
  `role_tool_use_check --json`; same `FAIL: <role>: no rationale` / `offline role with tools` /
  `rationale for an unknown role` lines, `FAIL: <doc> is stale; run ...`, `FAIL: <doc> unreadable (...)`,
  `role toolsets doc: OK`; exit 0 or 1 (an unreadable or malformed table prints `role toolsets doc: cannot read table <file>` and exits 1, as the Python script exited 1 when the table could not be produced), 2 for usage errors. The kind texts and per-role rationale move
  verbatim into the C++ file. `<doc>` prints as the path given (default `<root>/docs/lab/engineering/rounds/round4/role-toolsets.md`
  in native form, as Python's `str(Path)`).
- `mg_repo_check daw-reaper-reports RUN_ROOT_OR_RUN [--write]` and
  `mg_repo_check daw-ableton-reports RUN_ROOT_OR_RUN [--write]`: the same per-file/per-check lines, summary lines,
  `daw_reaper_reports: OK|FAILED` / `daw_ableton_reports: OK|FAILED`, comparison.json text and exit codes as the
  Python comparers. Relative paths resolve against `--root`.

### Python-faithful values (checks/r6_280_py.h, header-only, batch-local)

A small value type (None, bool, int, float, str, list, tuple, dict with insertion order) with: Python `==` (numeric
across int/float), `<` (numbers, strings, sequences lexicographically), `min`/`max` that keep the first of equals,
`repr`/`str` (float repr = shortest round-trip with Python's exponent rule; str repr with Python quote choice),
`format(x, '.6f')` via `std::to_chars` fixed (exact), `round(x, 6)` via `std::to_chars` fixed then `from_chars`
(correctly rounded, half-even on exact ties, as CPython), `round(x)` half-even, and `json.dumps(indent=2,
sort_keys=True, ensure_ascii=True)`. Conversion from mg::Json keeps the int/float distinction (json.loads semantics).
Kept batch-local (header in checks/, not a shared helper) so parallel batches do not collide; MG-845's
`helpers/py_json.h` can replace it in a later consolidation.

### DAW comparers

- `expected()` is computed from `oracle::parseSmf`, `noteSpans`, `tempoList`, `meterList`, `secondsAt`, with track
  and marker names decoded as Latin-1 (each byte one code point, UTF-8 in memory).
- Report values pass through with their JSON type (an integer report value prints `80`, a fraction `96.0`).
- Input sha256 uses `oracle::sha256Hex` on the file bytes.
- comparison.json is read as text with universal newlines (CRLF and CR -> LF) and compared with the fresh dump;
  `--write` (single run only) writes LF bytes.
- Run discovery: sorted `reaper-*` / `ableton-*` directories that hold `inputs/manifest.json` / `inputs.json`.

### Registrations (tests/repo_check/batches/r6-280.cmake)

- `governance.r6_metric_validity_table` -> `mg_add_repo_check(... CHECK metric-validity-table ARGS check
  PASS_REGULAR_EXPRESSION "metric validity table: OK")`, TIMEOUT 120 kept; old block removed from
  tests/r6_metric_validity.cmake (comment pointer left).
- `governance.daw_reaper_reports` -> `CHECK daw-reaper-reports ARGS .autonomy/evidence/MG-104`, pass expression
  `daw_reaper_reports: OK`; `governance.daw_ableton_reports` -> `CHECK daw-ableton-reports ARGS
  .autonomy/evidence/MG-295`, pass expression `daw_ableton_reports: OK`; old blocks removed from
  tests/governance/CMakeLists.txt (comment pointers left).
- `core.role_toolsets_doc` -> batch-local driver `tests/repo_check/drivers/r6-280-role-toolsets.cmake`: runs
  `$<TARGET_FILE:mg_core_tests> role_tool_use_check --json` (`execute_process`, `TIMEOUT 120`), fails with
  `role toolsets doc: <exe> --json exited <rc>` when the program fails, saves stdout under the build tree, then runs
  `mg_repo_check role-toolsets-doc check --root <src> --table <file>`; pass expression `role toolsets doc: OK`. The
  registration appends `core.role_toolsets_doc\trole-toolsets-doc` to `MG_REPO_CHECK_REGISTRATIONS` so the batch
  parity check sees it. Old block removed from tests/mcp/CMakeLists.txt (comment pointer left).
- tools/repo_check/CMakeLists.txt: one block adds the two independent oracle sources to mg_repo_check.

### Parity before deletion

`.autonomy/evidence/MG-862/parity_run.py` (evidence only, `python -I`) runs each Python script and its subcommand on
the current tree and on planted cases built in a scratch folder: metric table (the seven self-check plants as real
files plus a missing table and the write output), role toolsets doc (stale doc, missing rationale, offline role with
tools, unknown-role rationale, write output), REAPER (copies of committed run files with: a note count, pitch, CC,
tempo and marker changed in a report; a sha mismatch; a missing report; a stale comparison; a version 1 run with
known findings; newest run version 1; `--write` bytes), Ableton (planted Live reports derived from the committed
inputs: agree, note changed, note count changed, tempo/signature changed, muted note, load error, missing and stale
comparison, pending run, `--write` bytes). It records exit codes, sorted defect lines and full output equality in
parity.md, and exit/defect count/16-hex digest in tests/repo_check/parity/r6-280.json. Defect lines: lines that
start with `FAIL`, contain ` DIFFER`, ` finding`, `differs`, `missing`, `no REAPER report`, `no Live report`,
`version 2 required`, `is stale`, `card `, `self-check not detected` (the per-check filters are in the driver).

### Test names before/after

`ctest --preset windows-msvc-release -N` saved before the switch and after; the diff (empty) goes to
`.autonomy/evidence/MG-862/ctest-names.diff`.

## Traceability

| Spec scenario | Named test | Evidence |
|---|---|---|
| US1 AS1 (current tree) | the four named tests | ctest logs, parity.md current-tree cases |
| US1 AS2 (side by side) | - (evidence run) | parity.md, tests/repo_check/parity/r6-280.json |
| US1 AS3 (metric plants) | governance.r6_metric_validity_table (built-in self-checks), governance.r6_repo_check_helpers | parity.md metric cases |
| US1 AS4 (role doc plants) | governance.r6_repo_check_helpers (role-toolsets-doc self-test) | parity.md role cases |
| US1 AS5 (REAPER plants) | governance.r6_repo_check_helpers (daw-reaper-reports self-test) | parity.md REAPER cases |
| US1 AS6 (Ableton plants) | governance.r6_repo_check_helpers (daw-ableton-reports self-test) | parity.md Ableton cases |
| US2 AS1-AS3 (byte identity) | governance.r6_metric_validity_table, core.role_toolsets_doc, governance.daw_reaper_reports (stored records) | parity.md write cases |
| US3 AS1, AS4 | governance.r6_repo_check_batch_parity | ctest log |
| US3 AS2 | - | git-ls-files.txt |
| US3 AS3 | - | ctest-names.diff |

## Files

- tools/repo_check/checks/metric_validity_table.cpp, role_toolsets_doc.cpp, daw_reports.cpp, r6_280_py.h (new)
- tools/repo_check/CMakeLists.txt (oracle sources block)
- tests/repo_check/batches/r6-280.cmake, tests/repo_check/parity/r6-280.json,
  tests/repo_check/drivers/r6-280-role-toolsets.cmake (new)
- tests/r6_metric_validity.cmake, tests/mcp/CMakeLists.txt, tests/governance/CMakeLists.txt (registrations removed)
- deleted: scripts/metric_validity_table.py, scripts/role_toolsets_doc.py, scripts/daw/reaper_report_compare.py,
  scripts/daw/ableton_report_compare.py, tests/oracles/smf_reader_independent.py
- docs naming them: docs/guides/daw-compatibility.md, docs/production/midi-production-export.md,
  scripts/daw/reaper_import_check.lua (comment), tests/core_standalone/role_tool_use_check.cpp (comment)
- evidence: .autonomy/evidence/MG-862/

## Project Structure

### Documentation (this feature)

```text
specs/862-mg-862-checks-batch-metric-validity-table-role-toolsets/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/repo-check-subcommands.md
├── checklists/requirements.md, checklists/build.md
└── tasks.md
```

### Source Code (repository root)

```text
tools/repo_check/checks/   new subcommands (glob-registered)
tests/repo_check/          batch list, parity record, driver
```

**Structure Decision**: extend the existing mg_repo_check program; no new target.

## Assumptions

- A1 (recommended, reversible): generated files keep their text byte-identical, including the sentences that name the
  old Python generator; defect hints keep their wording for parity. A follow-up may reword both together with a
  regeneration.
- A2: no harness under tests/scripts/ drives these checks (scripts inventory), so no harness is folded in.
- A3: tests/oracles/smf_reader_independent.py is deleted here because its last importers go; MG-861's parity covers
  the C++ reader that replaces it.
- A4: CTest lists are the same in the core presets: `core.role_toolsets_doc` keeps running there (mg_repo_check and
  mg_core_tests are built in core builds); the gate covers the core run (B6).
- A5: the Ableton committed run has no reports (pending), so the comparison logic is proven by planted runs only.
- A6: Python's uncaught exceptions (for example a corrupt MIDI file) print a traceback; the C++ comparer prints one
  line `<name>: <reason>` and exits 1 (same exit code); not a recorded parity case.

## Known issues

- Analyze round 1: 0 CRITICAL, 0 HIGH; C1 (MEDIUM, offline task) fixed in T023. LOW: U1 header self-test lives in daw_reports.cpp (batch-local header, accepted); I1 corrupt-MIDI traceback outside parity (A6).

## Complexity Tracking

None.
