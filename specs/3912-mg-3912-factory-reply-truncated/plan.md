# Implementation Plan: Factory reply cut off at the output limit (MG-3912)

**Branch**: `feat/factory-reset-and-config-dir` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3912-mg-3912-factory-reply-truncated/spec.md`

## Summary

The function that classes a factory reply gets one more class, `truncated`, decided by the final stop reason before the
"has text" rule. The record writer stores the partial text for it. The bench part and the attempt import treat it as not
finished. Nothing else reads the difference: held cells are already never sent again, not delivered and shown to a person.

Extension: a small reader takes the continuation facts from the raw stream (`factory_join.cpp`). The class rule and the
record use them. The Claude Code runner gets an option, set only by the factory route, that ends the child at the synthetic
message. The arm gets `allow_continuation`.

The whole song: `songText` in `factory_cells.cpp` is the one reader of an attempt's text for the import, the post and the studio. The
BAR rule and the exact join are in `factory_join.cpp`. A person's acceptance is a file of its own beside the record
(`acceptance.json`), written by `factory accept-join`. The warning for effort `max` is one function in `factory_spec.cpp`, shown by the
command line and by the studio.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: none new

**Storage**: attempt `record.json` (new values of existing fields) and `reply.txt`

**Testing**: CTest: `core.factory_run` (class rules), `cli.factory_cli_route` (fake Claude program, planted
streams), the attempt import test

**Target Platform**: Windows x64 (primary), Linux x64, macOS arm64

**Project Type**: command-line tool over a core library

**Performance Goals**: none

**Constraints**: records of replies with any other stop reason keep their fields and values

**Scale/Scope**: changes in about twenty source files, twelve planted streams, tests, docs

## Constitution Check

| Principle | Result |
|-----------|--------|
| I Native toolchains | Pass: standard C++20 |
| II Local-first, deterministic core | Pass: Qt-free, no new input |
| III Safe optional integrations | Pass: never an automatic resend |
| IV MIDI correctness | Pass: a half song is no longer taken for a whole one |
| V Proportionate verification | Pass: the planted cases of all four stories and the existing suites |
| VI Honest claims | Pass: the record says that the reply was cut off |
| VII Privacy | Pass: the reply text is stored where replies are stored today |

Checked again after the design below: no change.

## Project Structure

### Documentation (this feature)

```text
specs/3912-mg-3912-factory-reply-truncated/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/truncated-class.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/factory.h             # the class list comment
src/ai/factory/factory_run.cpp               # the class rule and the record
src/ai/factory/factory_cells.cpp             # bench state
src/orchestration/factory_record.cpp         # the attempt import refuses it
src/orchestration/factory_from_cell.cpp      # the import uses the text the runner chose
src/orchestration/factory_post.cpp           # so does the post step; the first-pass mark
src/gui/factory_ask_view.cpp                 # so does the studio's open
src/ai/factory/factory_join.cpp              # continuation facts of a stream, the join without a guess
src/ai/factory/factory_spec.cpp              # the arm setting
src/qt/claude_cli.cpp, factory_cli_route.cpp # ends the child; the route's facts
src/ai/provider/claude_cli_stream.cpp        # `<synthetic>` is no model
src/orchestration/factory_provenance.cpp, factory_songs.cpp # the marks
src/gui/factory_run_page.cpp                 # the warning in the plan view
src/cli/factory_batch_cli.cpp                # shows the setting and the warning; `factory accept-join`
src/cli/factory_cli.cpp, factory_post_cli.cpp # print the seam warnings
tests/tools/fake_claude_cli.cpp              # notes the start of a second reply
docs/cli/README.md
tests/fixtures/claude_cli/                   # the planted streams
tests/core_standalone/factory_run_check.cpp
tests/cli/factory/test_factory_cli_route.cpp
tests/cli/factory_from_cell.cmake, tests/qt/test_claude_cli_stream.cpp, tests/gui/test_factory_panel.cpp
```

**Structure Decision**: extend the existing rule; no new source file.

## Complexity Tracking

No violations.
