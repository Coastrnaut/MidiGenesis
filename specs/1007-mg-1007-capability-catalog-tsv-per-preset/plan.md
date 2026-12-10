# Implementation Plan: Capability catalog TSV per preset and platform

**Branch**: `round8/mg-1005-1010-census` | **Date**: 2026-12-09 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1007-mg-1007-capability-catalog-tsv-per-preset/spec.md`

## Summary

One new mg_repo_check subcommand, `capability-catalog`, reads MG-1005 census TSVs and a reviewed taxonomy table and
writes `catalog.tsv` (one row per census row: capability, origin, critical, honesty flags, needs_review) and
`summary.txt` (denominators per capability and config/platform, honest denominator, retry-is-not-pass, unmapped
count, removal outcomes, disclosed denominator changes against a previous catalog). A CMake driver builds the slot's
own census and catalog. No test is run; no timing sample is taken.

## Technical Context

**Language/Version**: C++20; CMake 3.25+ script for the driver

**Primary Dependencies**: standard library; MG-1005 census schema `mg.test_census/1` (columns by header name)

**Storage**: files only (census TSVs, taxonomy, critical, removals, known-flaky, previous catalog; outputs in `--out`)

**Testing**: planted self-test; CTest `governance.r8_capability_catalog_selftest` and `governance.r8_capability_catalog`

**Target Platform**: Windows x64 (record), Linux and macOS (dev)

**Project Type**: command-line repository tool (one subcommand) plus a CMake driver

**Performance Goals**: inside the 300 s repo-check default on ~2,000 rows; no timing claim

**Constraints**: starts no process; deterministic; census placeholders kept; never writes a reviewer

**Scale/Scope**: 2,010 Release rows on the slot build; core/Linux/macOS lists later

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- I Native toolchains: C++20 tool, CMake driver, no Windows-only call. PASS
- II Offline, deterministic: no network, no process start, sorted output. PASS
- III Modular: self-registering check, group batch file only. PASS
- IV MIDI: not touched. N/A
- V Test-first: planted cases precede the run logic (tasks). PASS
- VI Honest: unmapped and flagged rows need review; retry never counts as a pass; removals blocked, never applied. PASS
- VII Privacy: placeholders kept; no path printed. PASS
- Scope: no ledger write, no S11 edit, mg_core untouched. PASS

Post-design re-check: unchanged, all PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1007-mg-1007-capability-catalog-tsv-per-preset/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/capability-catalog-cli.md
└── tasks.md
```

### Source Code (repository root)

```text
tools/repo_check/checks/capability_catalog.cpp   # new
tests/governance/r8/catalog_taxonomy.tsv         # new reviewed draft table
tests/governance/r8/catalog_run.cmake            # new driver
tests/repo_check/batches/r8-g2.cmake             # + registrations
tests/repo_check/parity/r8-g2.json               # + check entry
```

**Structure Decision**: one check file; data and driver beside the other G2 drivers (S1 append-only).

## Complexity Tracking

No violations.
