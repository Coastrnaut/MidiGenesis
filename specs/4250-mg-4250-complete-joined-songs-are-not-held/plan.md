# Implementation Plan: Complete joined songs are no longer held by the bar-number rule (MG-4250)

**Branch**: `feat/mg-4250-complete-joins` (cut from `feat/mg-4210-planned-dialect`) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4250-mg-4250-complete-joined-songs-are-not-held/spec.md`

## Summary

The bar rule keeps its three questions (a gap, a step back, an end that is missing). Only the count changes: the program's chart reader reads the
song up to the `BAR` line in question and says how many bars the pattern has by then. The same empty `BAR` line may stand twice. The record and
the note of a held song name the version of the rule (2, since 2026-12-23: 3).

## Technical Context

**Language/Version**: C++20 (MSVC, presets windows-msvc-ninja)

**Primary Dependencies**: the chart reader of mg_core (MG-3570); none new

**Storage**: the attempt's `record.json` gets `joined.bar_rule_version` for a judged song; no other file changes

**Testing**: core.factory_run (made-up songs), cli.factory_cli_route (a record made by the real command), cli.factory_from_cell (a record without
the field)

**Target Platform**: Windows x64 is of record; Linux and macOS build the same code

**Project Type**: CLI and core library

**Performance Goals**: at most one more reading of the text for each `BAR` line at a cut and each pattern end at a cut

**Constraints**: Qt-free core; joined text and request text unchanged; stored records unchanged

**Scale/Scope**: 4 source files, 2 test files, the command guide

## Constitution Check

*GATE: checked before Phase 0 and again after Phase 1.*

- I, native toolchains and Qt-free core: all changes are in the core. PASS
- II and III, offline by default, safe integrations: no connection, no resend. PASS
- V, proportionate and honest verification: the rule switched off is the planted fault; no provider is contacted; research's repeat on the real
  songs stays open until it is done. PASS
- VI, no unsupported claims: the guide says that the rule doesn't show that nothing is missing. PASS
- VII, privacy: no text of a real song enters the repository. PASS

## Project Structure

### Documentation (this feature)

```text
specs/4250-mg-4250-complete-joined-songs-are-not-held/
├── plan.md  research.md  data-model.md  quickstart.md
├── contracts/bar-rule.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
src/ai/factory/factory_join.cpp           the count, the empty BAR line, the version in the note
include/midigenesis/ai/factory.h          the version of the rule
src/ai/factory/factory_run.cpp            the version in the record
src/ai/factory/factory_cells.cpp          the words that say who accepted a join name the version, when there is one
docs/cli/README.md                        how bars are counted, the field
tests/core_standalone/factory_run_check.cpp, tests/cli/factory/test_factory_cli_route.cpp
```

Since 2026-12-23 also: src/ai/factory/factory_watch.cpp (the line with the finished songs), src/ai/factory/factory_run.cpp (the count and the status
field), src/orchestration/factory_reprove.cpp and src/cli/factory_batch_cli.cpp (the recorded version), tests/core_standalone/factory_watch_check.cpp,
tests/core_standalone/factory_reprove_check.cpp and tests/core_standalone/factory_seam_damage_check.cpp.

**Structure Decision**: the rule stays one function in the join file. The count of joined songs is made in one place and printed by the one function that
every command and the studio already use for this line.

## Complexity Tracking

No violation of the constitution.
