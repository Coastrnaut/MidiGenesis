# Implementation Plan: A song stopped by a usage limit is named so, and the advice is to wait

**Branch**: `feat/mg-4745-limit-endings` (MG-4745) | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4745-mg-4745-usage-limit-named-wait/spec.md`

## Summary

The stream reader finds a usage limit with or without a result line and writes it into the cell's record of the stream. The factory takes it from that record, also
after it ended a continuation. One function writes the advice; the record, the run's messages, status, watch and the Run page all use it. Old records are read again
with today's reader when they are shown.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core without Qt; the Run page uses Qt 6

**Storage**: one new field in new records (`limit_answers`); `next_action` gets other words; old records only read

**Testing**: CTest with made-up streams and the stand-in Claude Code

**Target Platform**: Windows x64, Linux, macOS

**Project Type**: command line, core library, desktop studio

**Performance Goals**: an old stream is read only for a record with one of the five older codes, or a limit record without `limit_answers`

**Constraints**: no send, no hold and no exit code changes

**Scale/Scope**: 7 source files, 1 new test program, 3 extended tests, 1 guide page

## Constitution Check

| Principle | Check | Result |
|---|---|---|
| I Native toolchains | C++ and CTest | pass |
| II Offline core | pure functions over stored text | pass |
| III Safe integrations | nothing about sending changes; a possible charge is never called refused | pass |
| V Proportionate checks | one planted fault per point | pass |
| VI Honest quality | the true cause is named; old records are not rewritten | pass |
| VII Provenance | made-up fixtures only (FR-010) | pass |

Check after the design: unchanged.

## Design

| Requirement | Where | Change |
|---|---|---|
| FR-001, FR-003 | src/ai/provider/claude_cli_stream.cpp, `parseCliStream` | The limit search becomes one helper that looks only at what follows the last model output, called for an error result and, new, before "no result line". Without a result line a rejected event with extra usage doesn't count. A sign before the last answer goes into the message of `cli.uncertain` and `cli.network` |
| FR-002 | src/qt/factory_cli_route.cpp:117 (unchanged: it already hands on the record's limit); src/ai/factory/factory_run.cpp, before `classify` | `cli.continued` with a limit in `out.limit` becomes the failure of that limit; for every other ending without a limit code `out.limit` is dropped |
| FR-004 | claude_cli_stream.cpp:405-415 | no change; tests for both arms |
| FR-005 | factory_run.cpp:1524-1535 | the files are stored once and listed once; the advice names all |
| FR-006 | new src/ai/factory/factory_limit.cpp: `limitAdvice`; factory_run.cpp: `next_action`, stop and pause messages, closing message; factory_interleave.cpp: closing message | one function writes every sentence |
| FR-007 | src/gui/factory_run_page.cpp: `rerunSelected`, `makeRerunQuestion` | the question for a song with a limit whose answers are not known to be 0 |
| FR-008 | factory_limit.cpp: `usageLimitOf(run, cell, record)`, called by `cellStates`; note in factory_run.cpp (`runStatus`), factory_watch.cpp (`attention`), the Run page | reads the stored output again with `parseCliStream` and the arm of run.json; no write |
| FR-009 | the waiting of MG-3910 and the hold of MG-4047, both in factory_run.cpp | no change; existing tests stay green |
| FR-010, FR-011 | tests/fixtures/claude_cli/, docs/cli/README.md | made-up lines; text |

`cellStates` is the one place that all three displays read, so the advice of every record with a limit, new or old, is written there from the record's facts.

## Project Structure

```text
specs/4745-mg-4745-usage-limit-named-wait/   spec, plan, research, data-model, contracts, quickstart, tasks, checklists
src/ai/provider/, src/ai/factory/, src/gui/  as in the table
tests/qt/, tests/core_standalone/, tests/cli/factory/, tests/gui/
```

**Structure Decision**: existing folders; one new source file beside factory_cells.cpp, because factory_run.cpp is already large.

## Risks

- MG-4725 changes the same lines of the reader. This feature owns the rule and can join alone; MG-4725 follows and keeps the order of
  contracts/limit-advice.md.
- Existing tests look for "factory rerun" in limit advices. They are named in the commit that changes them.

## Complexity Tracking

No violation.
