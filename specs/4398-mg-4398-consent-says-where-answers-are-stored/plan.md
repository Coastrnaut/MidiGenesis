# Implementation Plan: The consent says where answers are stored (MG-4398)

**Branch**: `feat/mg-4374-consent-texts` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4398-mg-4398-consent-says-where-answers-are-stored/spec.md`

## Summary

One constant holds the sentence. The consent text ends with it. MG-4374 then asks everyone again who said yes to the text without it. Nothing else
changes: not the send, not the place of the files, not the other sentences.

## Technical Context

**Language/Version**: C++20 (MSVC, presets windows-msvc-ninja)

**Primary Dependencies**: none added

**Storage**: unchanged; `<data folder>/claude-cli/projects/<song id>/provider/claude-cli/replies/call-N.txt`

**Testing**: `test_verb_reply_kept` (offscreen: the studio's main window with a song on disk, its own send window and its own question box) and
`test_claude_cli_studio_route` (the exact text), both with the stand-in for Claude Code

**Target Platform**: Windows x64 is of record; Linux and macOS build the same code

**Project Type**: desktop program

**Performance Goals**: none; a text

**Constraints**: the wording waits for the owner's yes; it stands in one constant, and the tests read that constant

**Scale/Scope**: one header line, one source line, two tests, two places in one guide

## Constitution Check

*GATE: checked before Phase 0 and again after Phase 1.*

- I and II, native toolchains and Qt-free core: only the Qt part changes. PASS
- III, consent before a remote provider: the consent says more; nothing is sent without it. PASS
- V, honest verification: both halves of the sentence are tested on the person's way, each with a planted fault. PASS
- VI, no unsupported claims: the untrue sentence of the ledger row is not used. PASS
- VII, privacy: a person learns what stays on the computer before the first send. PASS

## Project Structure

### Documentation (this feature)

```text
specs/4398-mg-4398-consent-says-where-answers-are-stored/
├── plan.md  research.md  data-model.md  quickstart.md
├── contracts/consent-text.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/qt/cli_studio_route.h      the constant with the sentence
src/qt/cli_studio_route.cpp                    the consent text ends with it
docs/guides/privacy-security.md                Your consent; What is kept
tests/gui/test_verb_reply_kept.cpp             the person's way: the question, the file, the library, the song's folder
tests/qt/test_claude_cli_studio_route.cpp      the exact text, the sentence once
```

**Structure Decision**: a named constant, so that the owner's wording can replace it in one place.

## Complexity Tracking

None.
