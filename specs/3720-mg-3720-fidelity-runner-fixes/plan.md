# Implementation Plan: Fidelity runner fixes (MG-3720)

**Branch**: `feat/mg-3728-import-fidelity` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

## Summary

Make `mg_evidence fidelity-run` call the product the way the product expects: the member's dialect on both stages, a
named dialect for dialect-less set B members, every call started through mg_evidence_poll's exec launch (arguments as
JSON, a timeout), a probe before row 1, an input sha check per member, and `--members members.json` accepted.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang) | **Primary Dependencies**: mg_evidence_lib, mg_core (chart), mg_evidence_poll
**Storage**: files (members.tsv, members.json, run.json, rows.tsv) | **Testing**: CTest `evidence.fidelity_*`, `cli.chart_import`
**Target Platform**: Windows x64 (runs of record), Linux, macOS | **Project Type**: CLI tooling
**Performance Goals**: one extra child start (the poller) per product call; probe cost one call per stage and dialect
**Constraints**: frozen fidelity definition ef73b4f7 unchanged; tests on planted MIDI only; no shell in launches
**Scale/Scope**: about 400 members per run

## Constitution Check

- Qt-free core: untouched (tools/evidence only). PASS
- Offline default: no network. PASS
- C++ tooling, no new Python. PASS
- Evidence integrity: inputs hashed per member, run records its options, no working copies. PASS

## Design

1. **Dialect per row** (FR-001..003): `rowDialect(m)` = m.dialect, else (set B) `--set-b-dialect`. Before run.json is
   written, members are checked: empty set A dialect or empty set B dialect without the option → `fail(5,
   "evidence.validation.runner_fault", ...)`. Import args: `{cmd, IN, "--dialect", D, "--out", OUT}`; export likewise.
2. **Launch** (FR-005..007): `product()` calls `runTimed({exe, args...}, work, stageTimeout)`. `!started` → throw runner
   fault (exit 5) out of the worker (caught, rethrown on the main thread after the pool joins; rows.tsv is not written).
   `exit` empty → `{false, "timeout"}` → category 2 with example `STAGE:timeout`. `runTimed` starts the poller with its own
   temp folder as working folder (the child's folder is in the spec), so a work folder holding `%` cannot be refused.
3. **Probe** (FR-004): after the option and member checks, before run.json: for each distinct row dialect, write
   `work/probe-D/probe.mid` (two notes) and run import then export on it (export only of a planted two-line chart when
   no import command). Not started, timeout or exit 2 → runner fault naming stage and dialect.
4. **Input sha** (FR-008): `sha256(bytes) != m.sha` → `d.add(kParse, 1, "input_sha_mismatch")`, no stage.
5. **members.json** (FR-009): `membersFile(path)`: a `.json` path reads `members_sha256` (or `sha256`) from it and loads
   `members.tsv` beside it, refusing (exit 5 runner fault) on a mismatch; a `.tsv` path as before. Used by run and report.
6. **Options**: `--set-b-dialect`, `--stage-timeout` (1..86400, default 600) added to fidelity-run's value options and
   usage; run.json records `set_b_dialect` and `stage_timeout_s`.
7. **Tests**: the stub product gains modes via the dialect name or the file name (`usage` dialect exits 2, a member
   named `hang` sleeps) and records its argv to `OUT.args` so tests check dialects and the `%`/apostrophe path. The test
   receives the poller path as argv[3] and calls `setProgramPath`. CLI test adds `midi-export i.mgchart --dialect
   industrial` (P4).

## Project Structure

```text
tools/evidence/fidelity_commands.cpp   runner and report changes
tools/evidence/proc.cpp                poller working folder
tests/evidence/fidelity/test_fidelity.cpp, tests/evidence/CMakeLists.txt
tests/cli/chart_import.cmake           P4 contract per dialect
```

## Complexity Tracking

None.
