# Implementation Plan: Lost lines at a join are noticed (MG-4251)

**Branch**: `feat/mg-4251-lost-lines` (cut from MG-4250 with MG-4208) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4251-mg-4251-lost-lines-at-a-join-are-noticed/spec.md`

## Summary

After a song is joined and can be read as a chart, one new function reads it with the program's chart reader and returns the signs of the five checks.
The runner writes them into the record. When the plan of the lane names a check as holding, a sign of that check holds the song: the joined text
is kept beside the answers, and `factory accept-join` offers exactly that text.

## Technical Context

**Language/Version**: C++20 (MSVC, presets windows-msvc-ninja)

**Primary Dependencies**: the chart reader of mg_core (MG-3570); none new

**Storage**: the attempt's `record.json` gets `joined.checks`; a song held by a check has its joined text in `joined-held.txt`

**Testing**: core.factory_run (made-up songs for every check and near misses, the setting, accept, the record), cli.factory_cli_route (plan, consent
and a held song through the real command with the stand-in for Claude Code)

**Target Platform**: Windows x64 is of record; Linux and macOS build the same code

**Project Type**: CLI and core library

**Performance Goals**: at most two more readings of the text per joined song

**Constraints**: Qt-free core; joined text and request text unchanged; stored records unchanged; plans without the setting keep their hash

**Scale/Scope**: 5 source files, 2 test files, the command guide

## Constitution Check

*GATE: checked before Phase 0 and again after Phase 1.*

- I, native toolchains and Qt-free core: all changes are in the core and the CLI. PASS
- II and III, offline by default, safe integrations: no connection, no resend; the setting is part of the approved plan. PASS
- V, proportionate and honest verification: each check switched off alone is a planted fault; no provider is contacted; research's repeat stays open
  until it is done. PASS
- VI, no unsupported claims: the record says "no sign found", the guide names what the checks can't see. PASS
- VII, privacy: no text of a real song enters the repository; the notes name lines and parts, not notes of the music. PASS

## Project Structure

### Documentation (this feature)

```text
specs/4251-mg-4251-lost-lines-at-a-join-are-noticed/
├── plan.md  research.md  data-model.md  quickstart.md
├── contracts/join-checks.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/factory.h          names and version of the checks, the sign, the field of the arm
src/ai/factory/factory_join.cpp           the five checks
src/ai/factory/factory_spec.cpp           the setting in the arm, refused when it can't work
src/ai/factory/factory_run.cpp            signs in the record; held when the setting says so
src/ai/factory/factory_cells.cpp          warnings; accept-join offers the held text; the signs stay after acceptance
src/cli/factory_batch_cli.cpp             plan, ask and consent show the setting
docs/cli/README.md                        the checks, the setting, what they can't see
tests/core_standalone/factory_run_check.cpp, tests/cli/factory/test_factory_cli_route.cpp
```

**Structure Decision**: the checks stand beside the bar rule in the join file, since they use the same small helpers.

## Complexity Tracking

No violation of the constitution.
