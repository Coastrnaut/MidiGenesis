# Implementation Plan: The guides name the batches that Offline doesn't stop (MG-4331)

**Branch**: `feat/mg-4374-consent-texts` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4331-mg-4331-guides-name-command-line-batches/spec.md`

## Summary

One sentence goes into three guides. A small check keeps it there; a test with the stand-in for Claude Code keeps the behaviour that it describes.

## Technical Context

**Language/Version**: Markdown; C++20 and CMake script for the tests

**Primary Dependencies**: none added

**Storage**: none

**Testing**: `docs.command_line_batches` (the sentence in its places) and `cli.factory_auto_usage` (batches from the command line, stand-in)

**Target Platform**: Windows x64 is of record; Linux and macOS read the same guides

**Project Type**: desktop program and command line

**Performance Goals**: none

**Constraints**: nothing under `src/`, `include/` or `tools/` changes for this feature

**Scale/Scope**: three guides, one new check, one test case

## Constitution Check

*GATE: checked before Phase 0 and again after Phase 1.*

- I and II, native toolchains and Qt-free core: no program code. PASS
- III, consent before a remote provider: unchanged; a batch from the command line still needs its recorded approval. PASS
- V, honest verification: the statement is checked against the behaviour, not only for its presence. PASS
- VI, no unsupported claims: "nothing leaves this computer" is limited to the studio. PASS
- VII, privacy: a person learns of an exception that sends data. PASS

## Project Structure

### Documentation (this feature)

```text
specs/4331-mg-4331-guides-name-command-line-batches/
├── plan.md  research.md  data-model.md  quickstart.md
├── contracts/sentence.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
docs/guides/ai-composer.md                                       Offline, Local only
docs/guides/privacy-security.md                                  How to stop; Local server
docs/cli/README.md                                               Song factory
tests/docs/command_line_batches/command_line_batches.cmake       the sentence in its places
tests/cli/factory/test_factory_auto_usage.cpp                    the behaviour
```

**Structure Decision**: the check of the guides needs no built program, so it is a script beside the other checks of the guides.

## Complexity Tracking

None.
