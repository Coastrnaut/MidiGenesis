# Implementation Plan: LOC classification, docs-read trace, regex census and dependency graph

**Branch**: `round8/mg-1005-1010-census` | **Date**: 2026-12-09 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1006-mg-1006-loc-classification-docs-read-trace/spec.md`

## Summary

Four new mg_repo_check subcommands, each one check file with planted self-tests: `loc-census` (physical, non-blank,
non-comment lines per tracked file, class from a reviewed table, unknown fails), `regex-census` (one row per pattern,
risk from fixed rules, purpose from a reviewed table, no deletion proposal, timings after the paid window),
`dep-graph` (compile command list plus static include scan, MG-1005 census for resources, conservative full-gate
verdict, snapshot with digest) and `read-trace` (record-format and strace traces, docs/specs reads per reader,
`dynamic-only` and `not traced`, outside and excluded paths never printed). Two CMake drivers prove the graph against
Ninja's planned rebuild of a three-unit fixture project and the trace against a fixture program that reads a docs
path built at run time.

## Technical Context

**Language/Version**: C++20; CMake 3.25+ scripts for the drivers

**Primary Dependencies**: standard library, mg_core JSON reader (as every check), in-tree sha256 (already linked),
the MG-1005 helpers (`optionValue`, CTest listing reader, census TSV schema `mg.test_census/1`)

**Storage**: files: inputs (`--files` list, tables, `compile_commands.json`, census TSV, traces), outputs in `--out`

**Testing**: planted self-tests; CTest registrations in `tests/repo_check/batches/r8-g2.cmake` (repository runs of
loc-census and regex-census, the dep-graph fixture driver, the read-trace fixture driver)

**Target Platform**: Windows x64 (record), Linux and macOS (dev); std::filesystem only

**Project Type**: command-line repository tool (subcommands of an existing program) plus test fixtures

**Performance Goals**: repository runs inside the 300 s repo-check default; no timing claim, no timing sample

**Constraints**: checks start no process (drivers do); no network; deterministic; root-relative output; holdout and
outside paths never printed

**Scale/Scope**: ~21,850 tracked files (LOC), ~600 regex mentions in C++ and ~250 CMake files with MATCHES/REGEX,
~2,225 compile units

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- I Native toolchains: C++20 in mg_repo_check; fixture project uses the configured compiler through CMake/Ninja;
  no Windows-only call. PASS
- II Offline, deterministic: no network; checks start no process; sorted outputs. PASS
- III Modular: self-registering checks; group batch file; no shared list edited. PASS
- IV MIDI: not touched. N/A
- V Test-first: planted cases per scenario before the run logic (tasks order); CTest names in the contract. PASS
- VI Honest: unknown class fails; unclassified regex marked; skipped fixture is skipped, never passed; `not traced`
  never "no reads"; no timing numbers. PASS
- VII Privacy: holdout and outside paths replaced; placeholders. PASS
- Scope: mg_core and src/ untouched (the product trace seam is MG-1025); no ledger write; S11 not edited. PASS

Post-design re-check: unchanged, all PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1006-mg-1006-loc-classification-docs-read-trace/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/census-tools-cli.md
└── tasks.md
```

### Source Code (repository root)

```text
tools/repo_check/checks/
├── loc_census.cpp            # new
├── regex_census.cpp          # new
├── dep_graph.cpp             # new
└── read_trace.cpp            # new
tests/governance/r8/
├── loc-classes.tsv           # new reviewed class table
├── regex-purposes.tsv        # new reviewed purpose table
├── dep_graph_fixture/        # new: CMakeLists.txt, shared.h, mid.h, a.cpp, b.cpp, c.cpp
├── dep_graph.cmake           # new driver
├── read_trace_fixture.cpp    # new test-only program
└── read_trace.cmake          # new driver
tests/repo_check/batches/r8-g2.cmake   # + registrations, fixture executable target
tests/repo_check/parity/r8-g2.json     # + four checks
```

**Structure Decision**: one check file per subcommand in the existing program; data tables and fixtures beside the
G2 drivers under tests/governance/r8/ (S1, append only).

## Complexity Tracking

No violations.
