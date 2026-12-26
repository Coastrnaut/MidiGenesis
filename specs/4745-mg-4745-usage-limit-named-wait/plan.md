# Implementation Plan: A song stopped by a usage limit is named so, and the advice is to wait

**Branch**: `spec/uncertain-sends` (MG-4745) | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4745-mg-4745-usage-limit-named-wait/spec.md`

## Summary

One core function finds a usage limit in a stream, with or without a result line. The stream reader, the factory after an ended continuation, and the
reader of old records all use it. One function writes the advice.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core without Qt; the Run page uses Qt 6

**Storage**: no new field; `next_action` gets other words; old records only read

**Testing**: CTest with made-up streams and the stand-in Claude Code

**Target Platform**: Windows x64, Linux, macOS

**Project Type**: command line, core library, desktop studio

**Performance Goals**: an old stream is read once per status call, and only for codes `cli.model_swap` and `cli.error_result`

**Constraints**: no send, no hold and no exit code changes

**Scale/Scope**: 5 source files, 1 new test, 3 extended tests, 1 guide page

## Constitution Check

| Principle | Check | Result |
|---|---|---|
| I Native toolchains | C++ and CTest | pass |
| II Offline core | pure functions over stored text | pass |
| III Safe integrations | nothing about sending changes | pass |
| V Proportionate checks | one planted fault per point | pass |
| VI Honest quality | the true cause is named; old records are not rewritten | pass |
| VII Provenance | made-up fixtures only (FR-010) | pass |

Check after the design: unchanged.

## Design

| Requirement | Where | Change |
|---|---|---|
| FR-001, FR-003 | src/ai/provider/claude_cli_stream.cpp, block "MG-4047: only Claude Code's own words name a limit" | moved into `cliLimitOfStream(own words, stream, pinned)`; called for an error result and, new, before "no result line" |
| FR-002 | src/ai/factory/factory_run.cpp:1423-1428 and the outcome of `cli.continued` | when the response is `cli.continued`, ask `cliLimitOfStream` over the raw stream; a limit replaces failure, code and `limit` before `classify` |
| FR-004 | claude_cli_stream.cpp:405-415 | no change; tests for both arms |
| FR-005 | factory_run.cpp:1524-1535, 1642-1645 | names all files |
| FR-006 | factory_run.cpp:303, 305, 333 and the halt messages :1757-1790 | one function `limitAdvice(limit, kept files, answers, now)` gives the sentences of the spec; the halt message drops "sent again only by factory rerun" for limits |
| FR-007 | src/gui/factory_run_page.cpp:410-435 | the question also for a refused song with `limit` and at least one answer |
| FR-008 | src/ai/factory/factory_cells.cpp beside `safetyStopOf` (:205); factory_run.cpp:909; factory_watch.cpp; the Run page | `usageLimitOf(run, cell)`: only for the two older codes, no other model; gives the limit for note and advice |
| FR-009 | the waiting of MG-3910 and the hold of MG-4047, both in src/ai/factory/factory_run.cpp | no change; existing tests stay green |
| FR-010, FR-011 | tests/fixtures/claude_cli/, docs/cli/README.md | made-up lines; text |

## Project Structure

```text
specs/4745-mg-4745-usage-limit-named-wait/   spec, plan, research, data-model, contracts, quickstart, tasks, checklists
src/ai/provider/, src/ai/factory/, src/gui/  as in the table
tests/qt/, tests/core_standalone/, tests/cli/factory/, tests/gui/
```

**Structure Decision**: existing folders.

## Risks

- MG-4725 changes the same lines of the reader. It is built first; this feature adds its call before MG-4725's new rule.
- Existing tests look for "factory rerun" in limit advices. They are named in the commit that changes them.

## Complexity Tracking

No violation.
