# Implementation Plan: A resumed AI run asks before it goes on with another model (MG-4765)

**Branch**: `feat/mg-4765-resume-same-model` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/4765-mg-4765-resume-same-model/spec.md`

## Summary

The run's resume record gets the model's name, the kind of provider and the earlier models. `resumeRun` builds the connection first
(this sends nothing), compares it with the record, and asks through a prompter before every other question. A run that uses AI and
finds none is not resumed. The studio hands the session the names it did not have: that of a local model and that of the AI song
flow's connection.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: Qt 6 Widgets (Session tab); mg_core for the run records, unchanged

**Storage**: the resume record, a draft in the song folder; three optional fields, no migration

**Testing**: CTest, `backlog.mg_4765.*`, offscreen, mock providers only

**Target Platform**: Windows x64 first; no platform code

**Project Type**: desktop app with a library core

**Performance Goals**: none; one more comparison at a click

**Constraints**: the question sends and writes nothing; MG-4749's and MG-4783's rules and texts are not edited

**Scale/Scope**: one song's one interrupted run

## Constitution Check

- I/II: no platform code; the core is not touched. PASS
- III: no new contact, no silent switch: this feature removes one. Consent stays as it is. PASS
- V/VI: every rule is tested with a mock through the session, one through the studio's window. PASS
- VII: the record gets two names; no address, key or account. PASS
- Studio 2.0: no automatic resend, no contact on reopening. PASS

Re-checked after design: no violation; Complexity Tracking stays empty.

## Project Structure

### Documentation (this feature)

```text
specs/4765-mg-4765-resume-same-model/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/resume-question.md
└── checklists/
```

### Source Code (repository root)

```text
src/gui/composer_session.{h,cpp}     the record's fields, the comparison, the question, no resume without the AI
src/gui/mainwindow.cpp               the local model's name in the session's provider supplier
src/gui/ai_song_flow.cpp             the flow's model name handed to the run
tests/gui/test_mg4765_resume_model.cpp, tests/qt/CMakeLists.txt
docs/guides/ai-composer.md           one sentence at Resume interrupted run
```

**Structure Decision**: everything is in the Session tab's service, which already owns the record and the other questions at Resume.
`coordinator.cpp` and `llm.cpp`, which the ledger entry names, are not changed (research R1).

## Complexity Tracking

No entries.
