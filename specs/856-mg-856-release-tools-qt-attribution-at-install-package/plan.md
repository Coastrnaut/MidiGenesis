# Implementation Plan: Release tools in portable C++ (MG-856, R6-281)

**Branch**: `feat/mg-856-release-qt-attribution` | **Date**: 2026-12-04 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/856-mg-856-release-tools-qt-attribution-at-install-package/spec.md`

## Summary

Port the four release tools to `mg_repo_check` subcommands and CMake drivers so that install and packaging need only
CMake and the C++ tools:

| Former file | Replacement | CTest name (kept) |
|---|---|---|
| scripts/qt_attribution.py | `mg_repo_check qt-attribution generate/check`, run at install by `cmake/qt_attribution.cmake` through `install(CODE)` | governance.qt_attribution |
| scripts/check_package.py | `mg_repo_check check-package` (static checks, report) plus `cmake/check_package.cmake` (ZIP extraction, clean-PATH launch checks) | (gate steps package-check / zip-check) |
| scripts/sbom.py | `mg_repo_check sbom` | governance.sbom |
| scripts/distribution_check.py | `mg_repo_check distribution` | governance.distribution |
| tests/scripts/test_qt_attribution.py, test_sbom.py, test_distribution_check.py | `--self-test` of the subcommands (planted cases) plus the `cmake -P` driver of governance.r6_install_without_python | same names |

Outputs (attribution page, SPDX SBOM, package report, distribution report) are byte-identical to the Python tools for
the same inputs. The one new test, `governance.r6_install_without_python`, runs the install-time attribution step,
the SBOM and the package check with Python removed from PATH on a fixed synthetic tree and compares the three
outputs byte for byte with golden files made by the Python tools before their deletion.

## Technical Context

**Language/Version**: C++20 (MSVC, portable standard library only); CMake 3.25+ script mode

**Primary Dependencies**: mg_repo_check helpers (repo_check.h, helpers/py_json.h for json.dumps-exact output),
the oracle SHA-256 (tests/oracles/fileformat/sha256.cpp, already linked); a new header-only SHA-1 for SPDX checksums

**Storage**: files only (install tree, JSON/HTML outputs)

**Testing**: CTest (mg_add_repo_check registrations, one `cmake -P` driver), self-tests with planted cases

**Target Platform**: Windows x64 build host; code portable (no Windows-only API)

**Project Type**: build/release tooling inside the repository (development tool, never installed)

**Performance Goals**: each self-test under 30 s; install-time page generation under 5 s

**Constraints**: offline, no download, Qt-free, no `cmd`/`powershell`/windows.h in new code, release on hold (no tag,
upload or publication), MIT license and every third-party text kept

**Scale/Scope**: ~1,240 Python lines (4 tools) and ~930 harness lines replaced; 4 new check sources, 2 CMake drivers

## Constitution Check

- I Native Windows toolchain: MSVC + CMake presets; no WSL/MinGW. PASS
- II Local-first, offline: no network, no provider, 0 USD. PASS
- III Safe optional integrations: Qt-free tool (links mg_core only). PASS
- V Test-first: each planted case of the former harness runs in a self-test; the new driver test is written before
  the install rule switch. PASS
- VI Honest quality: parity record with both verdicts per case; deviations listed. PASS
- VII License preservation: all third-party texts kept; a missing attribution still fails; MIT intact. PASS
- No src/ change (P2 boundary). PASS

## Design

### Subcommands (tools/repo_check/checks/)

- `release_util.h` (header-only, shared by the four checks): Python-faithful helpers: `fnmatch.fnmatchcase`,
  Windows `Path` ordering (lower-cased components), html.escape, html.unescape (numeric references and the named
  entities used by the Qt documentation), SHA-1, file SHA-256 via the oracle, recursive key sort for
  `json.dumps(sort_keys=True)`, Python `repr` of the launch list, UTF-8 decode with replacement.
- `qt_attribution.cpp`: `qt-attribution generate --qt-docs DIR --package DIR [--out FILE] [--qt-version V]` and
  `qt-attribution check --package DIR [--attribution FILE] [--qt-docs DIR]`; tables (Qt DLLs, FFmpeg DLLs, plugin map,
  allowed tags) and every message as in the Python tool; hand-written scanners replace the regular expressions with
  the same leftmost/non-greedy semantics. Exit 0/1/2 as before.
- `check_package.cpp`: `check-package <prefix> [--manifest OUT] [--source TEXT] [--launch] [--no-gui]
  [--launch-results FILE] [--launch-plan]`. Static rules (REQUIRED, REQUIRED_GLOBS, FORBIDDEN_NAMES,
  FORBIDDEN_SUFFIXES, developer-path markers, attribution coverage through the qt-attribution check function), the
  manifest (`json.dumps(indent=2)` + newline) and the summary line with the Python `repr` of the launch list.
  `--launch-plan` prints the launch table (program, arguments, expected exit, gui flag) for the driver;
  `--launch-results` reads the driver's results (one record per launch) into `launch_checks` and turns unexpected
  exits into problems.
- `sbom.cpp`: `sbom [--root DIR] [--package DIR] [--out FILE] [--created TS]`; same packages, rules, forbidden
  patterns, SPDX ids, verification codes, namespace digest, key order and messages.
- `distribution.cpp`: `distribution [--root DIR] [--manifest FILE | --package DIR] [--sbom FILE] [--report FILE]`;
  same register, notices, package and SBOM rules; regular expressions of the notices rules use `std::regex`
  (ECMAScript, icase) where they need no look-behind; whole-word `mentions` and heading sections are hand-written.
- Every subcommand has `--self-test` (the former harness cases, planted in temporary trees) and `--plant DIR`
  (writes every planted case with a `cmd.txt` argument line, for the parity run).

### CMake drivers

- `cmake/qt_attribution.cmake`: inputs MG_QT_ATTRIBUTION_TOOL, MG_QT_DOCS, MG_QT_PACKAGE, MG_QT_ROOT; runs
  `mg_repo_check qt-attribution generate` with `execute_process` and stops with the OD-3 FATAL_ERROR on failure.
  Usable by `include()` from `install(CODE)` and by `cmake -P`.
- `cmake/MidiGenesisInstall.cmake`: the Python lookup and call are replaced by `install(CODE)` that sets the inputs
  (tool = `$<TARGET_FILE:mg_repo_check>`) and includes `cmake/qt_attribution.cmake`; when the tool target or the Qt
  documentation is missing the same warning as before is printed and the package check fails on the missing page.
- `cmake/check_package.cmake`: inputs MG_PKG_TOOL (default: the Release build of mg_repo_check), MG_PKG_PREFIX or
  MG_PKG_ZIP, MG_PKG_MANIFEST, MG_PKG_LAUNCH, MG_PKG_NO_GUI. ZIP: list with `cmake -E tar tf`, refuse an absolute
  or `..` member ("FAIL: unsafe path in zip: <name>"), extract with `file(ARCHIVE_EXTRACT)` into a work folder,
  require exactly one top-level folder. Launch: only when the static check passes; each program runs with
  `cmake -E env` (Qt variables and CMAKE_PREFIX_PATH unset, PATH = package bin, System32, SystemRoot),
  `TIMEOUT 120`, working directory = package root, empty stdin; results go to a file passed to the second
  `check-package` call that writes the report.
- Callers switched (command line only): cmake/gate.cmake steps package-check and zip-check, scripts/run-gates.ps1
  and scripts/release_regression.ps1 package steps (the latter two are ported later by MG-857/858; only their command
  line changes here), scripts/feature_evidence.py and tools/ledger/reports.cpp (`package` token source), guides that
  name the old command.

### Tests (tests/repo_check/batches/r6-281.cmake, parity tests/repo_check/parity/r6-281.json)

| Test | Command | Pass |
|---|---|---|
| governance.qt_attribution | `mg_repo_check qt-attribution --self-test` (harness cases plus the live install rules and guide-named programs) | `qt-attribution self-test: OK` |
| governance.sbom | `mg_repo_check sbom --self-test` | `sbom self-test: OK` |
| governance.distribution | `mg_repo_check distribution --self-test` (live documents plus planted defects) | `distribution self-test: OK` |
| governance.r6_install_without_python | `cmake -P tests/repo_check/drivers/r6-281-install-without-python.cmake` | `install without python: OK` |
| governance.r6_repo_check_batch_parity | existing; reads r6-281.json | `batch parity: OK` |

The three former tests move from tests/governance/CMakeLists.txt (inside `if(Python3_FOUND)`) to the batch file; the
check-package planted cases run inside governance.qt_attribution (as before: the qt-attribution self-test calls the check-package case function). governance.r6_install_without_python
uses golden files in tests/repo_check/r6-281/ (synthetic Qt documentation pages, a mini repository root, the package
file list) and a stand-in program (tests/repo_check/drivers/package_standin.cpp, exits 2 when named
`midigenesis_visualhost`, else 0, and records its PATH) for the launch and ZIP cases.

### Parity procedure

`.autonomy/evidence/MG-856/parity_run.py` (evidence script, `python -I`, run while the Python files exist) plants
every case with `--plant`, runs old and new tools on each case in its own copy with relative arguments, compares exit
code and defect lines (FAIL/UNRESOLVED/ERROR lines), byte-compares written outputs, and writes parity.md and
r6-281.json. Then one commit per tool deletes the Python file and switches its registration; `ctest -N` names before
and after are diffed. The real install tree (`cmake --install` of the slot's Release build into out/) is compared
byte for byte: attribution page, SBOM (fixed `--created`) and package report, old tools with Python versus new tools
with Python removed from PATH.

## Files

tools/repo_check/checks/{release_util.h, qt_attribution.cpp, check_package.cpp, sbom.cpp, distribution.cpp},
cmake/{qt_attribution.cmake, check_package.cmake, MidiGenesisInstall.cmake, gate.cmake},
tests/repo_check/{batches/r6-281.cmake, parity/r6-281.json, drivers/r6-281-install-without-python.cmake,
drivers/package_standin.cpp, r6-281/**}, tests/governance/CMakeLists.txt; deleted: scripts/{qt_attribution,
check_package, sbom, distribution_check}.py, tests/scripts/{test_qt_attribution, test_sbom,
test_distribution_check}.py; callers: scripts/run-gates.ps1, scripts/release_regression.ps1,
scripts/feature_evidence.py, tools/ledger/reports.cpp, docs that name the old commands.

## Assumptions

- Planted cases live in the C++ self-tests (precedent MG-844..851), written to temporary folders; `--plant` exports
  them for the parity run. Recommended over committed fixture trees: no duplicated copies of the live license
  documents.
- Wording deviations (recorded in parity.md, parity digests compare after this normalisation only): hints that name
  the deleted script (`run scripts/qt_attribution.py generate`, `review and extend scripts/qt_attribution.py`) name
  `mg_repo_check qt-attribution` instead; the SBOM creator stays `Tool: midigenesis-sbom.py-1` (part of the byte
  identical document).
- Developer-path markers: the former list named one developer's home folder; the new list uses the generic
  `\Users\` and `/Users/` markers (stricter superset; no user name in the repository). Recorded as a deviation.
- Error texts for unreadable input (Python exception messages) are not reproduced byte for byte; exit code 2 is.
- The release regression runner and offline probe keep running as they are; only their package-check command line
  changes (MG-857/858 port them).
- Real launches of Qt programs are never run directly by the agent; the launch path is tested with the stand-in.

## Known issues

- The Python `\s`/`\w` classes are Unicode-aware; the C++ scanners treat ASCII whitespace plus U+0085/U+00A0 and
  the Unicode spaces as whitespace and every non-ASCII code point as a word character. Differences can only appear
  for unusual non-ASCII text next to a matched phrase; none occurs in the live tree or the fixtures.
- Analyze round 1: U1 (LOW) launch-results format lives in contracts/cli.md only.
- Launch path deviations (cmake/check_package.cmake, recorded in parity.md context): a launch that times out or ends
  with an abnormal Windows status is recorded with CMake's text result (for example "Process terminated due to
  timeout") and becomes a problem line instead of a Python exception; ZIP members with a drive prefix are refused as
  unsafe as well (stricter); the driver's own FAIL lines for ZIP refusal go to stderr (CMake `message`), the report and
  summary line still come from `check-package` on stdout.
- html.unescape covers numeric references and a fixed named-entity subset (all entities found in the Qt 6.11.1
  attribution pages plus common ones); an unknown named entity is left unchanged.

## Project Structure

Documentation in `specs/856-mg-856-release-tools-qt-attribution-at-install-package/` (plan.md, research.md,
data-model.md, contracts/cli.md, quickstart.md, tasks.md). Source as listed under Files.
