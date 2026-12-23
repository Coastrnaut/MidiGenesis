# Implementation Plan: Write works in a song made from an AI chart (MG-4447)

**Branch**: `feat/mg-4447-write-in-an-ai-song` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4447-mg-4447-write-in-an-ai-song/spec.md`

## Summary

Write in the brief part stores the AI's song on the run's own draft line. In a song made from an AI chart, the owner's
MG-3573 rule refuses that store after the paid send. The repair:

1. The person's run marks its draft line in the `branch.created` event of that line, with the run's id.
2. The change request can name the run that writes it ("own run", for agent patches only). The AI-notes rule gives way only
   when all of these hold: the line is a draft, it is marked for that run, its head is still the version it was made from
   (only the copy), and the change is the run writer's agent patch. Everything else is as today.
3. Write stages a stand-in song through the same path, with nothing written, before the request is shown, and again right
   before the send. A refusal turns Send off and says why: 0 starts and 0 requests.

The repair request keeps a candidate (an event of the candidate flow), not a version on the line, so it needs no exception
(research R3). Apply and Discard are unchanged.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)

**Primary Dependencies**: mg_core (workspace service, chart project; Qt-free), the studio's brief part (Qt Widgets),
orchestration sentence_song

**Storage**: the song's workspace store (SQLite or memory). Its existing `branch.created` event carries the mark; no
schema change.

**Testing**: `core.chart_project` (mg_core_tests, `tests/mgl/chart_project_check.cpp`) for the rule;
`tests/gui/test_verb_reply_kept.cpp` (the Api and Cli helpers: Claude API route over a scripted provider, Claude Code route
over the fake program) for the person's way

**Target Platform**: Windows x64 of record; Linux and macOS through the same code (no platform code)

**Project Type**: desktop application with a Qt-free core

**Performance Goals**: the stand-in stage is one read transaction with an empty song, so it costs less than a commit and
writes nothing

**Constraints**: the owner's rule of 2026-12-13 unchanged outside the run's own line; mg_core stays Qt-free; no request
before Send; no automatic resend

**Scale/Scope**: 3 source areas (service.h/.cpp, chart_project.h/.cpp, sentence_song.cpp); brief_editor.cpp only if a test
shows it is needed; 2 test files

## Constitution Check

| Principle | Check | Result |
|---|---|---|
| I Native toolchains | No platform code; Windows outputs unchanged except for the new behaviour | pass |
| II Offline deterministic core | The change is in mg_core (Qt-free) and sentence_song; no network, no Qt | pass |
| III Safe optional integrations | No new outbound path; a refused Write sends nothing (fewer requests, not more); no fallback or switch | pass |
| IV Verified MIDI / locks | Locks, scope and the stale check still come first and are unchanged on the run's line (FR-002) | pass |
| V Honest verification | Focused tests on both routes plus three planted faults; what ran is stated in converge.md | pass |
| VI No unsupported claims | No quality claims | pass |
| VII Provenance / privacy | The mark is the run id (no personal data); the writer provenance stays on the song | pass |
| Studio 2.0 | One service path; the person's Apply is still the only way onto the main line; the draft is the proposal | pass |

No violations. Post-design re-check: unchanged (the data model adds one optional request field, never stored, and one
event field).

## Project Structure

### Documentation (this feature)

```text
specs/4447-mg-4447-write-in-an-ai-song/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/own-run-line.md
├── checklists/
└── tasks.md            (by /speckit-tasks)
```

### Source Code (repository root)

```text
include/midigenesis/workspace/service.h        ChangeRequest::ownRun; createRunBranch
include/midigenesis/workspace/chart_project.h  checkAiChartNotes: the own-run exception documented
src/workspace/service.cpp                      writeBranch writes the mark; prepare checks the request's run
src/workspace/chart_project.cpp                the exception in the rule
src/orchestration/sentence_song.cpp            startRun marks; Write's store names the run; stand-in stage before the send
src/gui/brief_editor.cpp                       no change expected: a refused prepareWrite already turns Send off
tests/mgl/chart_project_check.cpp              the rule's cases (core)
tests/gui/test_verb_reply_kept.cpp             the person's way, both routes
```

**Structure Decision**: existing modules only; no new targets or CMake changes.

## Complexity Tracking

None.
