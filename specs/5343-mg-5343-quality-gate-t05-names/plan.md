# Implementation Plan: Criterion T05 of the release quality report names only tests that exist

**Branch**: `feat/g17-audit-faults-2` | **Date**: 2026-12-29 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/5343-mg-5343-quality-gate-t05-names/spec.md`

## Summary

T05 in the table of criteria loses the four tests that are no longer registered and gets a title that fits. The negative suite gets the
list of registered tests already; it now also compares T05 with it. The committed report's entry T05 is brought in line.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Apple Clang)

**Primary Dependencies**: none new

**Storage**: the committed report `docs/lab/engineering/release/quality-gate.json` and `quality-gate.md`

**Testing**: CTest `governance.quality_gate`, `governance.quality_gate_negative` and the self-test shards of `mg_repo_check`

**Target Platform**: Windows x64 (of record), Linux x64, macOS arm64

**Project Type**: repository tool

**Performance Goals**: none

**Constraints**: the recorded test run in the report is not touched

**Scale/Scope**: one table entry, four test cases, one report entry

## Constitution Check

| Principle | Check |
|---|---|
| I Native toolchains | C++ only; no platform code. |
| II Offline, deterministic core | The tool is not part of the core and starts no process. |
| III Safe optional integrations | No provider, no network, no spend. |
| IV Verified MIDI | No music is touched. |
| V Honest verification | Test first. T05 promises only what its tests check. The recorded run is not changed. |
| VI No unsupported claims | The title gets narrower, not wider. |
| VII Privacy and licence | Nothing personal is stored or shown. |

No violation, before and after the design.

## Design by FR

- **FR-001, FR-002**: `automatic()` in `tools/repo_check/checks/quality_gate.cpp`: T05 "Threat model, ledger and architecture checks
  clean" with `governance.threat_model`, `governance.ledger_validator` and `governance.architecture`.
- **FR-003**: unchanged code (`testsOutcome`); two new cases guard it: one in the self-test, one in the negative suite.
- **FR-004**: `cmdNegative`: a new case `t05_names_registered_tests`. It uses the list of the build (`--registered`), like the case
  `recorded_run_missing_registered_test`, and is skipped with it.
- **FR-005**: no other entry of the table is touched.
- **FR-006**: title, evidence and detail of T05 in both report files are edited by hand to what the tool calculates from the recorded
  run. `governance.quality_gate` compares every field and the whole text of the summary.

## Project Structure

```text
specs/5343-mg-5343-quality-gate-t05-names/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
└── checklists/requirements.md, checklists/criterion.md

tools/repo_check/checks/quality_gate.cpp             the table, cmdNegative, selfTest
docs/lab/engineering/release/quality-gate.json, .md  the entry T05
```

**Structure Decision**: the cases stand in the existing suites, so no registration changes. No contract file: no command, option or file
format changes.

## Notes

`mg_ledger bind` was not run: this branch may not build, so there is no `mg_ledger`. The ledger entry already names this folder.

## Complexity Tracking

None.
