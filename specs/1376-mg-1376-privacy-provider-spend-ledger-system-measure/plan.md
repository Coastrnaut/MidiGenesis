# Implementation Plan: Cost per accepted song, retries, discards and fallbacks included (MG-1376)

**Branch**: `feat/spec-ahead-1` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A pure, read-only report over one factory run folder: every attempt of every planned cell (run.json `cells`) is read
from `cells/NNN/attempt-K/record.json` (`mg.factory.attempt/1`, written in src/ai/factory/factory_run.cpp:700-790) and
priced with the same rule `spendSoFar` uses (include/midigenesis/ai/factory.h:227-234, src/ai/factory/factory_run.cpp:308):
reported `cost_usd_eq` with a settled budget receipt, else the run plan's `caps.cell_worst_usd_eq`, else unknown. Accepted
cells are the delivered ones (latest attempt replied, the rule of `completion`) or, with `--picks`, the delivered cells
named by `readPicks` (include/midigenesis/orchestration/factory_songs.h:36). The factory batch CLI
(src/cli/factory_batch_cli.cpp, beside `cells` and `status`) gains `factory accepted-cost --run DIR [--picks] [--json]`.
Nothing is sent, written or retried.

## Built 2026-12-31 on top of main

- main had no such report: `factory song-usage` (MG-1378) gives tokens only. The report uses today's readers and adds none:
  `cellStates` (it knows kept replies, joins and live runners), `startedWithoutFolder` (MG-4833) and `readPicks`.
- The total equals `spendSoFar` for the same folder; the test compares the two.

## Technical Context

**Language/Version**: C++20 (MSVC primary, GCC/Clang)
**Primary Dependencies**: mg_core orchestration unit (new `src/orchestration/factory_accepted_cost.cpp` with header
`include/midigenesis/orchestration/factory_accepted_cost.h`; it reads the ai factory records and calls `readPicks` from the
same unit), factory batch CLI
**Storage**: none new; reads run.json, picks.json and attempt records
**Testing**: Qt-free program `factory_accepted_cost_check` (tests/core_standalone/factory_accepted_cost_check.cpp)
registered in tests/privacy_provider.cmake as `backlog.cap_0090.ac01_measure_retrie_accepted_song_cost`; CLI test
`cli.cap_0090_factory_accepted_cost` (tests/cli/factory_accepted_cost.cmake, registered in tests/cli/CMakeLists.txt beside
`cli.factory_post`); existing `core.factory_run`, `core.factory_cells` stay green
**Target Platform**: Windows x64 (record), Linux and macOS dev
**Project Type**: desktop app with a Qt-free core and CLI
**Performance Goals**: one pass over the run folder (a few hundred records)
**Constraints**: read-only; zero outbound connections; no credential reads; Qt-free core
**Scale/Scope**: one new source and header, one CLI row, two tests, interface index regeneration

## Constitution Check

- I/II Qt-free, offline core: the report is in mg_core orchestration and opens files only. Pass.
- Spend safety: reservation before send, no automatic resend and no silent route or key switch stay as they are in the
  runner (MG-3656, MG-3675, MG-3681); this feature only reads. Pass.
- Evidence honesty: unknown never zero; mock never real (FR-002, FR-007). Pass.
- Tests: planted folders and mock records only. Pass.

## Project Structure

### Documentation (this feature)

```text
specs/1376-mg-1376-privacy-provider-spend-ledger-system-measure/
├── plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/accepted-cost.md
└── checklists/requirements.md, checklists/accepted-cost.md
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/factory_accepted_cost.h   # new: AttemptCost, AcceptedSongRow, AcceptedCostReport
src/orchestration/factory_accepted_cost.cpp                 # new: acceptedCosts(runDir, usePicks), acceptedCostJson
src/cli/factory_batch_cli.cpp                               # row `accepted-cost`; kBatch gains "accepted-cost"
tests/core_standalone/factory_accepted_cost_check.cpp       # backlog.cap_0090.ac01_*
tests/privacy_provider.cmake                                # registration
tests/cli/factory_accepted_cost.cmake, tests/cli/CMakeLists.txt   # cli.cap_0090_factory_accepted_cost
tests/resources/generated/reference/interfaces/interface-index.json  # regenerated (new CLI row, new schema)
```

**Structure Decision**: mg_core sources are globbed per module (src/CMakeLists.txt:16-38): the new file needs only a
re-run of `cmake --preset`. The report lives in orchestration because `readPicks` lives there and orchestration already
reads ai factory records (src/orchestration/factory_from_cell.cpp includes midigenesis/ai/factory.h).

**Shared with**: src/cli/factory_batch_cli.cpp and its kBatch set with MG-1378 (`factory song-usage`); tests/privacy_provider.cmake
with MG-1314, MG-1374, MG-1375, MG-1377, MG-1378; MG-1338 (operator: present) is expected to read `mg.factory.accepted_cost/1`
instead of planning its own sums. No function, command, schema or test name of a sibling folder is reused.

**Splits**: none needed for the agent part. Operator-run part: reading the figure on real run folders.

## Complexity Tracking

None.
