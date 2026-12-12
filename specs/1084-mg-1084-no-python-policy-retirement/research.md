# Research: No-Python policy and retirement (MG-1084)

Measured read-only on `2aff5be49`, holdout pruned.

## R1 - Where the check lives

- Decision: `python-policy` subcommand of `mg_repo_check` (tools/repo_check), registered as
  `governance.r8_no_python` and `governance.r8_no_python_selftest`.
- Rationale: MG-1082's census already reads the tracked-file list there; one tool, no Python.
- Alternatives: extending `python-census` (rejected: the census is a per-file record that must allow pending rows;
  the policy is the closing guard that allows none).

## R2 - What counts as active Python

- Files: tracked paths ending `.py` or `.pyw` in any letter case.
- Tests: the build's test listing (`ctest --show-only=json-v1`) passed as a file; a finding when a command or its
  first argument names `python`, `python3`, `py`, ends in `python`/`python.exe`, or a property names
  `Python3_EXECUTABLE`.
- Allowed: `.specify/**` (Spec Kit, owner 2026-12-07), `tools/daw/ableton/**` (Ableton host script, MG-1020),
  historical files under `specs/` listed with sha256 (today `specs/rp-158-round6-inventory/*.py`), parked docs
  exception inactive (CLAUDE.md 2026-12-09/10).

## R3 - Coupling to remove

- `find_package(Python3)` in `tests/core`, `tests/governance`, `tests/mcp` CMakeLists.
- `Python3_EXECUTABLE` in 40 test CMake files (most removed with their tests by MG-1083/MG-1085; the rest here).
- Root `CMakeLists.txt` bytecode setter (MG-769 amendment 001 FZ-02 safeguard 2): removed only after X06; the
  freeze-env test that reads the frozen record value stays (reads history, sets nothing).
- CI: setup-python and `-DPython3_EXECUTABLE` in macos-ci; `MG_PYTHON3` and python.exe steps in windows-ci; the
  linux-ci equivalents.

## R4 - Retirement record

- Decision: `tests/governance/r8/python_retirement.tsv` (file, line, removed text, last commit, reason, keeping
  test), checked by the policy for non-empty reason and an existing keeping test name in the listing.
