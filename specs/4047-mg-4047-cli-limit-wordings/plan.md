# Implementation Plan: A factory run stops at every usage limit that Claude Code names today (MG-4047)

**Branch**: `feat/mg-4047-cli-limit-wordings` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4047-mg-4047-cli-limit-wordings/spec.md`

## Summary

The parser of Claude Code's output reads the words of the error result with one table of known wordings and returns the kind of
limit, a throttle, an ended login, an overload, or a key for an error that it does not know. A second commit puts the rejected
rate-limit event in front of the words, with the shared reader of MG-3929. The factory turns the kind into the run's end and
writes the limit into the attempt's record. The interleave passes a session limit, a model limit and the last unknown error on
from one run to the next.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: none new; the event reader of MG-3929 (`readingFromStream`)

**Storage**: attempt `record.json` (new optional field `limit`; the send's stream facts gain `limit` or `error_key`)

**Testing**: CTest: `test_claude_cli_stream` (every wording), `core.factory_run`, the interleave check, `cli.factory_cli_route` (fake Claude program)

**Target Platform**: Windows x64 (primary), Linux x64, macOS arm64

**Project Type**: command-line tool over a core library

**Performance Goals**: none; the event is read only for an error result

**Constraints**: request bytes, consent and plan hashes do not change; records without a limit or an unknown error keep their bytes

**Scale/Scope**: six source and header files, four test files, eight planted fixtures, one docs section

## Constitution Check

| Principle | Result |
|-----------|--------|
| I Native toolchains | Pass: standard C++20, no regular expressions |
| II Local-first, deterministic core | Pass: Qt-free parser and rules; same stream, same result |
| III Safe optional integrations | Pass: fewer sends than before, never a resend or a switch |
| IV MIDI correctness | Not touched |
| V Proportionate verification | Pass: a planted case for each wording and each rule; the old rule once as planted fault |
| VI Honest claims | Pass: the record names the source of the limit; the page says nothing about `-p` runs and the spec says so |
| VII Privacy | Pass: kinds, known words, a reset time and a hash; no reply text |

Checked again after the design below: no change.

## Project Structure

### Documentation (this feature)

```text
specs/4047-mg-4047-cli-limit-wordings/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/limits.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/claude_cli.h        CliLimit, the readers of the words
src/ai/provider/claude_cli_stream.cpp      the table, the order of the rules, the stream facts
include/midigenesis/ai/factory.h           SendOutcome.limit and errorKey, RunOptions.holdUntil and lastErrorKey, RunResult.modelLimit and errorKey
src/ai/factory/factory_run.cpp             class, run end, hold until the reset, record, repeated error
src/ai/factory/factory_interleave.cpp      arms of a limited model, hold and last error across runs
src/qt/factory_cli_route.cpp               hands the parser's facts to the factory
tests/qt/test_claude_cli_stream.cpp, tests/core_standalone/factory_run_check.cpp,
tests/core_standalone/factory_interleave_check.cpp, tests/cli/factory/test_factory_cli_route.cpp
tests/fixtures/claude_cli/                 limit_wordings.jsonl and seven streams
docs/cli/README.md                         the kinds, the codes, how a cell is sent again
```

**Structure Decision**: the words live beside the stream parser, because it alone sees Claude Code's error result; the factory sees only kinds.

## Complexity Tracking

No violations.
