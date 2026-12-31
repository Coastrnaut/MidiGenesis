# Implementation Plan: The factory names the true way on when the planned command line has changed

**Branch**: `feat/mg-5371-5375` | **Date**: 2026-12-30 | **Spec**: [spec.md](spec.md)

**State**: planned only. No code before the coordinator has read the spec and confirmed the first two clarifications, and no join before the owner's yes to the texts of [contracts/texts.md](contracts/texts.md).

## Summary

One function in the factory core tells which songs of a folder are unsent, uncertain or sent, from the records that are there. One text is made from it. The refusal at the start, the song's next step and the refusal of a folder with other command
lines use this text. The count of the limit takes a song that surely never started as 0, in the way that already exists for a song that ended its waiting without a start.

## Technical Context

**Language/Version**: C++20; the core without Qt

**Primary Dependencies**: the factory core (`mg::factory`), the command-line route in `src/qt`

**Storage**: the run folder as today; no new file and no new field in `run.json`

**Testing**: the stand-in program and the mock; no real send

**Target Platform**: Windows x64, Linux x64, macOS arm64

**Project Type**: command lines and studio

**Performance Goals**: none; the records are read once for a message

**Constraints**: the check sum rule, the approvals, the codes and the exit codes stay; no path to a start is added

**Scale/Scope**: three source files, one guide section, one test script and one core test

## Constitution Check

- Local first, no silent sending, nothing sent twice: no start is added, and an uncertain song is never listed as unsent. Pass.
- Approval by the person: a new folder needs its own approval. Pass.
- Qt stays out of the core: pass.
- Proportionate, honest verification: the advice itself is followed in a test, and the starts of the stand-in program are counted. Pass.
- After the design: the same.

## Project Structure

```text
include/midigenesis/ai/ (header of the factory run)   the list of unsent and uncertain songs; the text
src/ai/factory/factory_run.cpp                        next step of argv_mismatch; planRun; the count
src/qt/factory_cli_route.cpp                          the message of the refusal at the start
src/cli/factory_batch_cli.cpp                         the line about what the check sum covers (plan, consent)
docs/cli/README.md                                    the same, and the way on
tests/                                                a core test and a script with the stand-in program
```

## Order

Tests first: the texts, the followed advice, the folder of an older version, the count. Then the list and the text, then the three places that use them, then the count, then the guide.

## Complexity Tracking

None.
