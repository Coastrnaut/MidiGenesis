# Implementation Plan: After a crash the studio says what an AI run sent (MG-4783)

**Branch**: `feat/mg-4783-crash-says-true` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/4783-mg-4783-crash-says-what-was-sent/spec.md`

## Summary

A Qt-free, read-only count adds up what one run sent, over all its recorded loops. The Session tab asks it once when a song is opened and builds one
sentence from it, used both when no session was saved and behind a restored session. The run's resume record says whether its send records are complete.
A run that can cost money doesn't start while that record can't be stored, or while it or a send record in the song can't be read.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core (Qt-free) for the count; Qt 6 Widgets for the Session tab

**Storage**: the song's SQLite file, read only; the resume record (a workspace draft) gets one optional field, `requests`

**Testing**: CTest; `core.role_tool_loop_resume` for the count, `backlog.mg_4783.*` with a killed studio process and the studio window, offscreen, mocks only

**Target Platform**: Windows x64 first; no platform code

**Project Type**: desktop app with a library core

**Performance Goals**: one pass over the song's task events when a song with an unfinished run is opened; none otherwise

**Constraints**: nothing is sent, resolved or written on opening; MG-4749's resume rules are not edited; of its texts only the endings that promise something about answers and the reason for a run from the brief

**Scale/Scope**: up to 32 requests per run

## Constitution Check

- I/II: no new platform code; the core stays Qt-free and network-free. PASS
- III: no change to how a provider is chosen or asked. PASS
- V/VI: each statement is tested through the window with a mock after a real process end; "nothing was sent" only when the records show it. PASS
- VII: the new field holds one of two words; no content, no credential. PASS
- Studio 2.0: no automatic resend, no contact on reopening. PASS

Re-checked after design: no violation; Complexity Tracking stays empty.

## Project Structure

### Documentation (this feature)

```text
specs/4783-mg-4783-crash-says-what-was-sent/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/session-tab-text.md
└── checklists/
```

### Source Code (repository root)

```text
include/midigenesis/workspace/durable_tool_loop.h, src/workspace/durable_tool_loop.cpp                 every recorded loop of a run, strict about unreadable records
include/midigenesis/orchestration/durable_role_loops.h, src/orchestration/durable_role_loops.cpp       the count of one run
src/gui/composer_session.{h,cpp}                                                                       the field, the sentence, both status lines
tests/core_standalone/role_loop_resume_check.cpp                                                       the count
tests/gui/test_mg4783_crash_says_sent.cpp, tests/gui/test_composer_resume_run.cpp, tests/qt/CMakeLists.txt   the studio
docs/guides/ai-composer.md                                                                             one sentence
```

**Structure Decision**: the count sits beside `openRunLoops`, which reads the same records for the resume.
