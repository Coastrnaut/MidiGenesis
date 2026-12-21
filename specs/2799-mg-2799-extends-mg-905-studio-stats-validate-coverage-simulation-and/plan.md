# Implementation Plan: stats.py retirement tied to per-entry parity coverage (MG-2799)

**Branch**: `feat/g-tooling-checks` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/2799-mg-2799-extends-mg-905-studio-stats-validate-coverage-simulation-and/spec.md`

## Summary

A new self-registering mg_repo_check check `stats-entry-parity` (tools/repo_check/checks/stats_entry_parity.cpp)
computes, per C++ experiment entry, the validated statistics methods it names and those of them with no parity case,
compares that with a committed record (tests/governance/repo_structure/stats_entry_parity.tsv), and refuses a tree where
scripts/experiments/stats.py is gone while any method is still uncovered. Two CTest tests: planted self-test
(`backlog.r8_526.ac01`, AC-1 and AC-2) and the real tree (`backlog.r8_526.ac02`, AC-2). Nothing is retired.

## Technical Context

**Language/Version**: C++20, mg_repo_check (Qt-free tool, standard library plus the mg_core JSON reader)
**Primary Dependencies**: none new
**Storage**: one committed TSV record; reads validated_methods.json, parity cases.json, stats_oracle_coverage.tsv, entry sources
**Testing**: CTest `backlog.r8_526.ac01` (--self-test, 10 planted cases), `backlog.r8_526.ac02` (real tree),
`governance.r8_repo_check_subcommands` (subcommand list)
**Target Platform**: Windows x64 of record; Linux and macOS CI build mg_repo_check too
**Project Type**: repository check inside an existing CLI tool
**Performance Goals**: under 5 s on the real tree (62 entry files)
**Constraints**: read-only, offline, no process start, no Python, no edit of scripts/experiments
**Scale/Scope**: about 300 lines of C++, a 34-line record

## Constitution Check

*GATE: before Phase 0; re-checked after Phase 1.*

| Principle | Status |
|---|---|
| I Native toolchains | Pass: C++ and CMake; no new Python (CLAUDE.md tooling rule) |
| II Local-first, offline, deterministic | Pass: reads files only; sorted output |
| III Modular engines | Pass: one new check source, self-registered; mg_core untouched |
| IV MIDI correctness | Not touched |
| V Proportionate, honest verification | Pass: each defect kind has a planted case that must fail; guard-removed mutant refused |
| VI Honest claims | Pass: prints "every method covered: no" with the open ids; retires nothing |
| VII Provenance, privacy, licence | Pass: no research-owned file read or edited |

Post-design re-check: unchanged, no violations.

## Project Structure

### Documentation (this feature)

```text
specs/2799-.../
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/stats-entry-parity.md
└── tasks.md
```

### Source Code (repository root)

```text
tools/repo_check/checks/stats_entry_parity.cpp                 # new check + self-test (globbed by tools/repo_check/CMakeLists.txt)
tests/governance/repo_structure/stats_entry_parity.tsv         # new record
tests/repo_check/batches/mg-2799.cmake                         # backlog.r8_526.ac01, backlog.r8_526.ac02
tests/governance/repo_structure/repo_check_subcommands.txt     # + stats-entry-parity
tests/governance/gate_core_step/core-step-dropped-tests.tsv    # + two sorted rows
```

**Structure Decision**: a separate check rather than an extension of stats-oracle-coverage (MG-1083e), so the MG-1083e
check and its record stay unchanged and this check only reads that record.

## Design

1. Inputs: validated_methods.json `methods` member names (parsed with the mg_core JSON reader); cases.json `"method"`
   values; stats_oracle_coverage.tsv parity column (`-` = uncovered); files `e<digits>.cpp` of tools/evidence/entries
   (sorted); whether scripts/experiments/stats.py exists. An unreadable input exits 2.
2. Per entry: ids it names as a quoted string; uncovered = ids without a parity case (exact names, no alias).
3. Record compare and defects as in [data-model.md](data-model.md) and the contract.
4. Retirement: stats.py absent and not every method covered -> `retired-early`.
5. Output and exit codes as in [contracts/stats-entry-parity.md](contracts/stats-entry-parity.md).

## Complexity Tracking

No constitution violation to justify.
