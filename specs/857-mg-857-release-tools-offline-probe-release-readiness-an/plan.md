# Implementation Plan: Release tools: offline probe, release readiness and the release regression runner

**Branch**: `feat/mg-857-release-tools-offline-readiness` | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/857-mg-857-release-tools-offline-probe-release-readiness-an/spec.md`

## Summary

Port `scripts/offline_probe.py` to the `mg_repo_check offline-probe` subcommand, `scripts/release_readiness.py` to
`mg_repo_check release-readiness`, and `scripts/release_regression.ps1` to `cmake/release_regression.cmake`. Fold the
two Python harnesses (`tests/scripts/test_offline_probe.py`, `tests/scripts/test_release_readiness.py`) into C++ planted
cases (`--self-test`) and one `cmake -P` driver. Switch the CTest registrations under the same names, record parity,
delete the old files in the switch commit, and repoint the remaining Python consumers of the readiness module
(`scripts/final_reconcile.py`, `tests/scripts/test_ledger_extend*.py`, `tests/scripts/test_reconcile_no_side_effects.py`)
to the C++ summary through `MG_REPO_CHECK_EXE` (the MG-851 pattern).

## Technical Context

**Language/Version**: C++20 (MSVC, `/W4 /permissive-` through `mg_apply_flags`), CMake 4.4 script mode

**Primary Dependencies**: `mg_repo_check` helpers (`repo_check.h`, `helpers/py_json.h`, `checks/pystyle.h`); the
offline probe's platform layer uses the operating system's connection-table, process and socket interfaces (Windows:
IP Helper, Toolhelp, process creation, Winsock), isolated in one file

**Storage**: files only (reports, manifests, logs)

**Testing**: CTest (`mg_add_repo_check`, `PASS_REGULAR_EXPRESSION`, `cmake -P` driver); parity runner in Python run
once before deletion (evidence only, kept under `.autonomy/evidence/MG-857/`)

**Target Platform**: Windows x64 (product); tooling builds on any C++20 host, the observer reports "unavailable" off
Windows (as the Python tool did)

**Project Type**: repository tooling (CLI subcommands, CMake script)

**Performance Goals**: observer sampling period 5 ms (unchanged); readiness `verify` well under the 300 s test timeout

**Constraints**: same verdict lines and exit codes; byte-identical readiness report; Qt-free; offline (loopback only);
no download; no `cmd`/`powershell` in new code or CMake; no tags or releases

**Scale/Scope**: ~1,200 lines of Python/PowerShell plus ~600 lines of harness; 6 CTest names switched, 8 consumer
registrations get an environment variable

## Constitution Check

| Principle | Gate | Status |
|---|---|---|
| I Native Windows toolchain | MSVC + CMake presets; no WSL/MinGW | pass |
| II Offline core | no outbound connection; probe touches loopback only; mg_core untouched | pass |
| III Optional integrations | no provider code touched | pass |
| IV MIDI correctness | smoke still validates the generated MIDI through the CLI | pass |
| V Test-first | planted cases and driver written before the switch; parity before deletion | pass |
| VI Honest quality | readiness quality statement unchanged; observer limit stated in every report | pass |
| VII Privacy, license | env values never read out; no user paths in evidence; MIT kept | pass |

Post-design re-check: pass (the only deviation from the portable rule is the isolated observer layer, see Known
issues K1 and research R1).

## Project Structure

### Documentation (this feature)

```text
specs/857-mg-857-release-tools-offline-probe-release-readiness-an/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/cli.md
├── checklists/requirements.md, checklists/build.md
└── tasks.md
```

### Source Code (repository root)

```text
tools/repo_check/checks/release_readiness.cpp     # release-readiness: verify|write|check|summary, --self-test
tools/repo_check/checks/offline_probe.cpp         # offline-probe: selftest|watch|smoke|pre-acceptance|child|sink-check, --self-test
tools/repo_check/checks/offline_probe_os.h        # platform layer interface
tools/repo_check/checks/offline_probe_os.cpp      # platform layer (Windows implementation; unavailable stub elsewhere)
tools/repo_check/CMakeLists.txt                   # links the Windows system libraries when WIN32
cmake/release_regression.cmake                    # opt-in release regression runner (replaces scripts/release_regression.ps1)
tests/repo_check/batches/r6-282.cmake             # registrations of the six test names
tests/repo_check/r6-282/offline_probe_driver.cmake  # governance.offline_probe_negative (former harness)
tests/repo_check/parity/r6-282.json               # parity record
tests/regression/CMakeLists.txt, tests/round4_online.cmake, tests/governance/CMakeLists.txt,
tests/round5_handoff.cmake, tests/CMakeLists.txt  # old registrations removed / env var added
scripts/final_reconcile.py, scripts/online_offer_docs_check.py, tests/scripts/test_ledger_extend.py,
tests/scripts/test_ledger_extend_round5.py, tests/scripts/test_reconcile_no_side_effects.py  # consumers
docs/guides/privacy-security.md, docs/guides/provider-operations.md,
docs/lab/engineering/release/offline-regression.md (+ other engineering docs naming the old commands)
deleted: scripts/offline_probe.py, scripts/release_readiness.py, scripts/release_regression.ps1,
         tests/scripts/test_offline_probe.py, tests/scripts/test_release_readiness.py
```

**Structure Decision**: two new check files in the existing `mg_repo_check` program (glob picks them up), one
platform layer, one CMake runner, one batch file plus driver and parity record (the MG-836 batch pattern).

## Design

### release-readiness

- Modes: `verify` (report on stdout, exit 1 on integrity errors), `write` (writes
  `docs/lab/engineering/release/release-readiness.json` and `.md`, LF), `check` (stale detection, CRLF-normalised
  compare), `summary` (one-line JSON `{"verdict","decision","areas","owner_pending","errors"}` for consumers). Options:
  `--root DIR` (handled by the entry point), `--ledger PATH` (alternative ledger, relative to root when relative; used by
  the ledger extension tests, replacing their monkey-patch of `LEDGER`). Input errors print
  `release readiness: error: <message>` on stderr and exit 2.
- The gate is a line-by-line port using `py::Value` (ordered keys, Python `str()`), `py::dumps(v, 2, false)` + "\n"
  for the JSON report, Python `short()`/`cell()` semantics by code points.
- Constants copied verbatim with a source comment: `REAL_GATES`, `NON_MOCK_KINDS` (scripts/ledger.py), `MOCK_WORD`,
  `MOCK_KEYS`, `MOCK_PROVIDERS`, `ROUND4_AMENDMENTS`, `mock_marker` (scripts/final_reconcile.py).
- Tags: read without starting git: `<root>/.git` (directory, or a `gitdir:` file for worktrees), its `commondir`,
  loose refs under `refs/tags/` and `packed-refs`; names sorted by full ref name, short form as
  `for-each-ref --format=%(refname:short)`.
- Planted cases (`--self-test`, CTest `governance.release_readiness_negative`): every case of the former harness
  (38 cases) on a temporary tree built in C++ (581-feature ledger, evidence log, performance manifest, CI verdict,
  workflow, packaging review; a planted tag is a loose ref file). `--self-test --keep DIR` also writes each case tree
  for the parity runner.

### offline-probe

- Modes and options as the Python tool: `selftest`; `watch [--allow-loopback|--deny-loopback] [--expect-exit N]
  [--timeout S] -- CMD...` (prints the watch record as JSON, indent 2); `smoke --origin build-tree|package
  [--mcp-origin ...] --cli EXE --mcp EXE --studio EXE [--qt-bin DIR] [--timeout S] [--out JSON] [--python EXE]`;
  `pre-acceptance --studio EXE [--qt-bin DIR] [--timeout S] [--out JSON]`. Hidden helper modes: `child seeded|quiet|exit
  N` (the watched programs of the self-test and driver; replace the Python one-liners) and `sink-check N` (opens N
  connections to a proxy sink and prints its count).
- Portable part (offline_probe.cpp): argument parsing, loopback classification (own IPv4/IPv6 parser), environment
  scrub, pre-acceptance verdict, the watch loop (sampler thread with `std::thread`, 5 ms period, descendant refresh every
  10 samples), smoke plan, report JSON (`py::dumps`, indent 2), messages.
- Platform layer (offline_probe_os.cpp, interface offline_probe_os.h): connection rows (TCP4/TCP6 owner-pid-all,
  UDP4/UDP6 owner-pid), descendant set with the creation-time rule, process start with captured stdout/stderr,
  environment block, working directory and timeout kill (exit code 1 like Python's `kill`), a loopback proxy sink,
  current environment (names upper-cased on Windows like `os.environ`), own executable path, and the child helpers.
  On hosts without the Windows implementation every call reports the observer unavailable (exit 2).
- `--package-zip` moves to the regression runner: it extracts the package with CMake (unsafe-path and single-top-folder
  checks with the same messages) and calls `smoke --origin package`.
- `--self-test` (pure planted cases, also run by `governance.r6_repo_check_helpers`): the 12 classification rows, 5
  scrub checks and 10 pre-acceptance verdict checks of the former harness.
- Driver `tests/repo_check/r6-282/offline_probe_driver.cmake` (CTest `governance.offline_probe_negative`): runs
  `--self-test`, watch deny/allow on the seeded child (endpoints, violations, exit codes), the quiet child, the exit
  mismatch pair, `sink-check 2`, and `selftest`; prints `test_offline_probe: OK (<n> checks)`.

### release_regression.cmake

- `cmake [-DOUT_DIR=..] [-DREQUIRE_COMPLETE_MAPPING=ON] [-DKEEP_PACKAGE=ON] [-DJOBS=16] -P cmake/release_regression.cmake`.
  Same eleven steps and order; each step's output and errors go to `<out>/<step>.log` (`execute_process`
  `OUTPUT_FILE` = `ERROR_FILE`); `file(SHA256)`; TEMP/TMP for package, package-check and offline-smoke through
  `execute_process(ENVIRONMENT ...)` (CMake 4.4; `set(ENV)` around the call on older CMake); manifest assembled as text
  with the same keys in the former order (`string(JSON SET)` would sort keys and rewrite decimals), rewritten after every step; after a failure later steps are `skipped`; exit 1 via
  `cmake_language(EXIT 1)`. The offline-smoke step runs the same script in a sub-mode (`-DMG_RR_MODE=offline-smoke`) that
  extracts the package and runs `mg_repo_check offline-probe smoke --origin package`.

### Consumers

- `scripts/final_reconcile.py`: the readiness summary comes from `$MG_REPO_CHECK_EXE release-readiness summary --root
  <root>`; when the variable is unset or the program fails with an input error the readiness is reported unavailable
  with the message (the old `Fatal` path). Its CTest registrations (final_reconcile, its four negative suites, the three
  ledger extension suites, reconcile_no_side_effects) get `MG_REPO_CHECK_EXE=$<TARGET_FILE:mg_repo_check>`.
- `tests/scripts/test_reconcile_no_side_effects.py`: release readiness leaves the Python guard list and runs as a native
  tool (`verify`, `check`) with the before/after checks; the guard admits exactly `MG_REPO_CHECK_EXE release-readiness
  summary` as a child of final_reconcile.
- `scripts/online_offer_docs_check.py` requires `offline-probe pre-acceptance`; the guides and the offline regression
  page name the new commands.

### Parity

A Python runner (evidence only) runs old and new side by side before the deletion commit: readiness `verify`, `write`
(byte compare) and `check` on the current tree plus every planted case tree; offline probe `selftest`, the old harness vs
the new driver, `watch` deny/allow/quiet/exit cases, `pre-acceptance`, `smoke` (build tree), and the verdict function on
the planted records; regression runner ps1 vs cmake on an early-failure run (`JOBS=-1`) comparing manifest keys and step
statuses. Results go to `.autonomy/evidence/MG-857/parity.md` and `tests/repo_check/parity/r6-282.json`
(exit, defect count, digest of sorted defect lines).

## Assumptions

- A1 (reversible lead decision, security-conservative): the observer must read OS connection and process tables, which
  standard C++ cannot do. Weakening it (polling `netstat` through a shell, no process-tree attribution) would weaken a
  constitution security proof, so the Windows calls stay, isolated in `offline_probe_os.cpp` behind `_WIN32` with an
  "observer unavailable" stub elsewhere. Everything else in the probe is portable. MG-868's portability guard must list
  this file in its allowlist with this reason.
- A2: `write` output is byte-identical, so the generated text still says ``Generated by `python -I
  scripts/release_readiness.py write` `` and the STALE hints name the old script (MG-839 A2 precedent); a later
  cutover may reword them together with a report regeneration.
- A3: the readiness gate reads tags from the repository files; a root that has no `.git` reports no tags (git would
  search parent folders; the live root and the planted cases have their own `.git` or no repository above).
- A4: Python exception texts (JSON parse errors) are matched by exit code and message prefix only.
- A5: `mcp_end_to_end.py` (an MCP harness owned elsewhere) is still run by the smoke through `--python` (CMake passes
  `Python3_EXECUTABLE`).
- A6: The entry point consumes `--root`, `--files` and `--self-test` anywhere on the command line, also after `--` in
  `watch`; watched commands must not use those three words.
- A7: The regression runner is not run in full in a slot (Debug, core presets and the package; B6); parity uses an
  early-failure run and the manifest keys.

## Known issues

- K1: the observer layer is Windows-specific (A1); an observer for other hosts is future work.
- K2: historical handoff pages and research-owned docs under docs/lab cite the deleted commands; not edited (listed in
  the final report). `mg_repo_check handoff` still requires the historical resume text in the handoff pages.

## Complexity Tracking

| Violation | Why needed | Simpler alternative rejected because |
|---|---|---|
| Windows calls in tooling (portable rule) | the offline proof observes OS connection tables | netstat polling via a shell loses process attribution and the 5 ms rate (weaker security proof) and still is not portable |
