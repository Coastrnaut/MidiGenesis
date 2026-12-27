# Implementation Plan: A resumed AI run asks before it goes on with another model (MG-4765)

**Branch**: `feat/mg-4765-resume-same-model` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/4765-mg-4765-resume-same-model/spec.md`

## Summary

The run's resume record gets the model's name, the kind of provider and the earlier models. `resumeRun` builds the connection first
(this sends nothing), compares it with the record, and asks through a prompter before every other question. A run that uses AI and
finds none is not resumed. The studio hands the session the names it did not have: that of a local model and that of the AI song
flow's connection.

Second part (rulings 343, 348, 366): before a resumed run changes its record or sends anything, it is run once as a pure look: the
same roles, the same requests, a stand-in for the model that sends nothing, and records that are only read. A role whose stored
answer belongs to another request is named, and so is one whose request was sent and has no answer, unless the provider refused it; the
person is asked. The requests of all generations of a role count towards one call limit (ruling 392). While the run goes on, a wrapper around the model notes the
first request without an answer; the run then ends like one that the person stopped, and stays resumable. Each stored answer carries
the name and the kind of the model that gave it.

Third part (ruling 412): before a role sends anything, all its requests of this run are read, whichever settings they were sent with. The one that fits the settings
of now goes on; the others count towards the limit, hold an Abandon and lead to the question before a new request. The run's limit is handed down as "requests that
the run still allows" and checked only when a request would leave, so stored answers pass. A request of the first part that ended without an answer is
listed for the person at Resume. A role left without an answer or a call stops the run, and the coordinator names it.

Fourth part (FR-019): the session keeps one connection, that of its latest run, and a run whose plan waits holds only a plain pointer to it. Resume is refused first of all
while a run waits, and a start checks everything about its settings before it chooses a connection. Who drops the connection, and why no run still points to it then, is
in research R10.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: Qt 6 Widgets (Session tab); mg_core for the run records and the session

**Storage**: the resume record, a draft in the song folder: three optional fields; the event of a stored answer: two optional fields. No migration

**Testing**: CTest, `backlog.mg_4765.*`, offscreen, mock providers only

**Target Platform**: Windows x64 first; no platform code

**Project Type**: desktop app with a library core

**Performance Goals**: none. The look runs the offline part of the session's roles once at the click, and ends when every stored answer was looked at

**Constraints**: the question sends and writes nothing; MG-4749's and MG-4783's rules and texts are not edited

**Scale/Scope**: one song's one interrupted run

## Constitution Check

- I/II: no platform code; the core's new parts use no Qt. PASS
- III: no new contact, no silent switch: this feature removes one. Consent stays as it is. PASS
- V/VI: every rule is tested with a mock through the session, one through the studio's window. PASS
- VII: the record gets two names; no address, key or account. PASS
- Studio 2.0: no automatic resend, no contact on reopening, no paid request without the person's answer, no silent fallback. PASS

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
src/gui/mainwindow.cpp               the local model's name and a missing price in the session's provider supplier
src/orchestration/durable_role_loops.{h,cpp}  the look (rolesAskedAgain); the question before a new request; all generations of a role; how a stored request was asked
src/orchestration/coordinator.{h,cpp}, roles/  a resumed run stops at a role without an answer or a call and names it; who gave an answer
src/workspace/durable_tool_loop.{h,cpp}        the name with each answer; a refused request leaves the loop open; a failed request that the person decides about
src/ai/keys/budget.{h,cpp}, src/ai/provider/toolloop.{h,cpp}  which failures are no answer; the price before a request
src/gui/ai_song_flow.cpp             the flow's model name handed to the run
tests/gui/test_mg4765_resume_model.cpp, tests/core_standalone/role_loop_resume_check.cpp, tests/qt/CMakeLists.txt
docs/guides/ai-composer.md           Resume interrupted run; what a usage limit does to a resumed run
```

**Structure Decision**: the questions are in the Session tab's service, which already owns the record and the other questions at Resume.
What a stored answer fits, who gave it and when a run stops is decided in the core, where the requests are made. `llm.cpp`, which the
ledger entry names, is not changed (research R1).

## Complexity Tracking

No entries.
