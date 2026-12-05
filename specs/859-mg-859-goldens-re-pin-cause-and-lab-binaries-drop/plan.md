# Implementation Plan: Goldens, re-pin cause and lab binaries drop

**Branch**: `feat/mg-859-goldens-repin-labbin` | **Date**: 2026-12-04 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/859-mg-859-goldens-re-pin-cause-and-lab-binaries-drop/spec.md`

## Summary

Port the three MG-651/B5 tools into `mg_repo_check` subcommands and their harnesses into `cmake -P` drivers:

| Python (deleted) | C++ subcommand | CMake front end (runs the programs) | CTest name(s) |
|---|---|---|---|
| scripts/update_goldens.py | `goldens update --step preflight\|mcp\|pins\|report`, `goldens check-pins`, `goldens changed-lines`, `goldens serve-planted` | cmake/goldens_update.cmake | governance.r6_update_goldens_report, governance.r6_pin_manifest, governance.r6_mcp_interop_structural |
| scripts/repin_cause_check.py | `repin-cause --dump DIR [--json]` | cmake/repin_cause.cmake | governance.r6_repin_cause |
| scripts/lab_bin_drop.py | `lab-bin prepare\|finish\|imports` | cmake/lab_bin_drop.cmake | governance.lab_bin_drop |
| tests/r6/goldens/test_model_ref_single_source.py | `model-ref-single-source` (+ `--self-test`) | - | governance.r6_model_ref_single_source |

Harnesses folded in: tests/r6/goldens/{test_update_goldens,test_pin_manifest,test_mcp_interop_structural,
test_repin_cause,test_model_ref_single_source,goldens_common,fake_mcp_server}.py and tests/scripts/test_lab_bin_drop.py
become drivers under tests/repo_check/r6-284/ (update_goldens_driver.cmake, pin_manifest_driver.cmake,
mcp_structural_driver.cmake, repin_cause_driver.cmake, lab_bin_driver.cmake); the planted registry and session inputs
stay as fixture files in tests/r6/goldens/. tests/scripts/mcp_refresh_goldens.py (a Python forwarder to the deleted
front end) is deleted. All six registrations move to tests/repo_check/batches/r6-284.cmake (tests/lab_bin.cmake and
tests/r6/goldens/goldens_tests.cmake and their include lines removed); the five driver tests join the registration
list manually (the r6-278 pattern) so `governance.r6_repo_check_batch_parity` sees them. Parity record:
tests/repo_check/parity/r6-284.json; full lines in .autonomy/evidence/MG-859/parity.md.

## Technical Context

**Language/Version**: C++20 (MSVC, standard library only), CMake script mode (3.25+, `cmake_language(EXIT)` on 3.29+)
**Primary Dependencies**: mg_repo_check framework (MG-836); `helpers/py_json.h` (order-keeping JSON, json.dumps,
float repr); the SHA-256 of `tests/oracles/fileformat/sha256.cpp` already linked into mg_repo_check; a new
batch-specific header `checks/r6_284_util.h` (sorted/compact JSON dump, difflib changed-line count, CRLF
normalisation, key=value plan files, Python list repr)
**Storage**: files only (goldens, pin manifest, report JSON, lab drop folders, git dumps written by the front ends)
**Testing**: CTest drivers (`cmake -P`) on planted git repositories and planted trees under the build folder; C++
`--self-test` cases for the pure parts (pins rules, repin classification, porcelain parsing, PE imports, capture
records); parity runner run once for evidence (scratch, not committed)
**Target Platform**: Windows x64 now; portable code (no Win32, cmd, powershell)
**Project Type**: repository tooling (tools/repo_check, cmake/)
**Performance Goals**: each driver test under 120 s; front ends add under 2 s over the programs they run
**Constraints**: Qt-free, offline, `mg_repo_check` starts no process (the front ends do, with CMake timeouts),
identical verdicts, byte-identical goldens
**Scale/Scope**: 3 tools + 1 test check, 6 CTest names, 8 Python harness/helper files plus the forwarder deleted

## Design

### Golden front end (FR-001, FR-002)

`cmake -DREASON=<text> [-DCLASS=mcp,regression,journeys,pins] [-DBUILD_DIR=<dir>] [-DCONFIG=Release] [-DREPORT=<file>]
[-DROOT=<dir>] [-DMCP_SERVER="exe|arg|..."] [-DVERSION=<x.y.z>] [-DREPO_CHECK=<mg_repo_check>] -P cmake/goldens_update.cmake`
(the Python options map one to one; `-DCHECK_PINS=ON` runs check-pins). Steps, mirroring the Python order:

1. git: `status --porcelain --untracked-files=all` (stdout, stderr and exit code saved), `ls-files` (tracked list),
   `ls-files -z --cached --others --exclude-standard` (repository list, the `repo_files` rule), `rev-parse HEAD`.
2. `mg_repo_check goldens update --step preflight`: reason, class, git work tree, dirty tree, binary and freshness
   (link time or `<target>.tlog/<target>.lastbuildstate`, tracked src/include/CMakeLists inputs plus tests/ C++ sources
   for mg_core_tests), version (CMakeCache `CMAKE_PROJECT_VERSION`) refusals with the Python texts; exit 2 writes
   nothing. Success writes a plan file (`key=value`: classes, version, server, tests exe, sessions, oversized) and the
   snapshot of every existing target file (copies plus index) in a work folder outside the root.
3. Per class in the given order: `mcp` - the front end runs tests/cmake/mcp_stdio_test.cmake per session in write mode
   into a stage folder (TIMEOUT 1800), then `--step mcp` checks the catalogues agree and writes changed goldens with LF
   endings; `regression` - `mg_core_tests regression_tool check`, on failure `repin ... --reason`; `journeys` -
   `mg_core_tests round5_journeys_check ... --write-oracles`; `pins` - `--step pins` (manifest regeneration, refusing a
   determinism value changed in place). Any failure prints `update_goldens: FAIL ...` and exits 1.
4. `--step report`: compares the snapshot with the written files, writes `mg.goldens.report/1` (indent 2, ASCII) and
   prints the per-file lines and `update_goldens: OK N changed (report PATH)`.

Changed-line counts reproduce `difflib.SequenceMatcher(autojunk=False)` opcodes (CPython longest-match recursion);
line splitting is Python `str.splitlines` after CRLF to LF.

### Re-pin cause (FR-003)

`cmake -DRANGE=A..B [-DREPO=<dir>] [-DJSON=ON] [-DREPO_CHECK=...] -P cmake/repin_cause.cmake` dumps `rev-list --reverse
--no-merges`, then per commit `diff-tree --no-commit-id -r --name-status --no-renames --root`, `log -1 --format=%B` and
`show --format= --unified=0 --no-color --no-renames` into a dump folder (a failing git call writes `error.txt` with the
Python message). `mg_repo_check repin-cause --dump DIR [--json]` applies the unchanged rules (fixture class, product
change, trailer, reason entry, hex-only test source change) to the per-path sections of each patch and prints the
unchanged lines; exit 0/1/2.

### Lab binary drop (FR-004)

`cmake [-DREPO=] [-DBUILD_DIR=] [-DOUT=] [-DKEEP=10] [-DDRY_RUN=ON] [-DALLOW_STALE=ON] [-DPRESET=] [-DQT_BIN=]
[-DNO_WINDEPLOYQT=ON] [-DTIMEOUT=60] [-DREPO_CHECK=] -P cmake/lab_bin_drop.cmake`:
1. git `rev-parse HEAD`, `rev-parse --short HEAD`, `log -1 --format=%ct`, `status --porcelain=v1` (a failure:
   `lab_bin_drop: ERROR git ... failed: ...`, exit 1).
2. `mg_repo_check lab-bin prepare`: missing/stale refusals (stderr `lab_bin_drop: REFUSED ...`, exit 2), PE import
   walk for the non-Qt build DLLs, Qt bin from CMakeCache `Qt6_DIR`, prune plan; `--dry-run` prints the plan and
   writes nothing; otherwise it creates the staging folder, copies (with timestamps) and writes a plan file listing
   the Qt targets, the windeployqt decision and the captures to start (a non-PE file is never started).
3. The front end runs windeployqt (TIMEOUT max(timeout, 300)) and each capture (PATH and QT_PLUGIN_PATH as in Python,
   QT_QPA_PLATFORM=offscreen, empty stdin, TIMEOUT) and saves exit codes and output.
4. `mg_repo_check lab-bin finish`: Qt deploy record and env scripts, manifest (`mg-lab-bin-drop/1`, indent 1, sorted
   keys), replace the target folder, LATEST.txt, prune, `lab_bin_drop: OK ...`. A failure removes the staging folder.

### Model-reference single source (FR-005)

`mg_repo_check model-ref-single-source` runs the former test's checks on the root (git file list from the CTest
driver); `--self-test` runs the planted-copy cases (one-file edit, copying fixture named).

### Planted MCP server (FR-006)

`mg_repo_check goldens serve-planted --registry F --version X --model-ref-sha H --schema-sha H [--verbose]
[--drop TOOL] [--break nojsonrpc|both|extra]` replaces fake_mcp_server.py: same replies, compact JSON with sorted
keys, logs on stderr.

## Constitution Check

- I Native Windows toolchain: MSVC + CMake presets. PASS.
- II Offline, deterministic core: no network, provider or download; mg_core untouched (no src/ or include/ change). PASS.
- III Modular: one source file per subcommand, batch header r6_284_util.h; shared edits limited to the removed
  include lines and the pin manifest's regeneration notes. PASS.
- V Test-first: driver cases come from the harness lists and are run red (subcommand missing) before the bodies. PASS.
- VI Honest claims: parity on every planted case and byte-identical goldens recorded. PASS.
- VII Privacy: no home path or credential in evidence (temp roots redacted to `<tmp>`). PASS.
- Owner rule C++ first / portable (2026-12-04): Python files removed; program starts only in CMake. PASS.

## Project Structure

### Documentation (this feature)

```text
specs/859-mg-859-goldens-re-pin-cause-and-lab-binaries-drop/
├── plan.md  research.md  data-model.md  quickstart.md
├── contracts/commands.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
tools/repo_check/checks/
├── r6_284_util.h            # batch helpers
├── goldens.cpp              # goldens update/check-pins/changed-lines/serve-planted
├── repin_cause.cpp          # repin-cause
├── lab_bin.cpp              # lab-bin prepare/finish/imports
└── model_ref_single_source.cpp
cmake/goldens_update.cmake  cmake/repin_cause.cmake  cmake/lab_bin_drop.cmake
tests/repo_check/batches/r6-284.cmake
tests/repo_check/parity/r6-284.json
tests/repo_check/r6-284/{update_goldens,pin_manifest,mcp_structural,repin_cause,lab_bin}_driver.cmake
tests/r6/goldens/{planted_registry.json,session.in.jsonl,session2.in.jsonl}   # fixtures kept
```

**Structure Decision**: follow MG-852/854: subcommands self-register; drivers in tests/repo_check/r6-284/; front ends
in cmake/ beside agent_slot.cmake and gate.cmake.

## Assumptions

- A1 (reversible lead decision): the user-facing entry points are `cmake -P cmake/<tool>.cmake` front ends because
  the owner's portable rule puts program starts and timeouts in CMake and `mg_repo_check` starts no process; every
  decision and file write is in `mg_repo_check` (`goldens update --step ...`, `repin-cause`, `lab-bin`).
- A2: `tests/r6/goldens/` keeps its three data fixtures; its Python files go.
- A3: `test_model_ref_single_source.py` is an R6-249 test under tests/r6/goldens/ and is ported too (the plan moves
  all of them to CTest), as subcommand `model-ref-single-source`.
- A4: Paths inside messages use the platform's preferred separator, like Python's `str(Path)`.
- A5: Python texts that depend on a clock or an OS exception (`created_utc` digits, `str(TimeoutExpired)`, OSError
  texts) keep their shape, not their bytes; no test verdict depends on them.
- A6: Parity runs execute the Python originals once before deletion, in a scratch runner under the slot's out/
  folder; verdict lines are compared after replacing temporary roots with `<tmp>`.
- A7: The pin manifest's "why" notes naming update_goldens.py are updated in the switching commit with
  `Re-pin-cause: MG-859` (text only, no hash changes).
- A8: Research-owned docs/lab files naming the deleted scripts (outside docs/lab/engineering) are reported, not edited.

## Known issues

- F1 (LOW): the spec writes `--class`, the front end takes `-DCLASS=`; contracts/commands.md maps every Python option to
  its front-end variable.
- U1 (LOW): clock and OS-exception texts keep their shape only (A5).

## Complexity Tracking

No constitution violations.
