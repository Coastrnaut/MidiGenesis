# Implementation Plan: A paid plan of Compose is kept before it is used

**Branch**: `feat/mg-4802-paid-answers-kept` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/4802-mg-4802-paid-plan-kept/spec.md`

## Summary

The plan request gets one step between "the answer arrived" and "the answer is checked": the text goes to a file through `qt::keepNewCallFile`, the step that keeps Claude Code's replies. The compose job hands the step to the request; when the job ends, the window knows which files belong to it. A plan whose song was put in place is marked as used by renaming its file. Every other kept plan is named in a notice now and at each start. A small window lists the kept plans, shows them in the existing answer box and makes the song from one without a request.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)

**Primary Dependencies**: Qt 6 Widgets in the studio; the request step sits in the Qt-free core

**Storage**: text files in `<folder of library.sqlite>/compose-plans/replies/`

**Testing**: QtTest offscreen with a MOCK adapter behind the real provider chain; a killed child process

**Target Platform**: Windows x64 of record; Linux and macOS development builds

**Project Type**: desktop application

**Performance Goals**: storing an answer (at most 256 KiB) is one file write on the job's own thread

**Constraints**: what is sent stays byte-identical; no request at start or when a song is made from a kept plan; MG-4441 edits the same function

**Scale/Scope**: one new pair of source files in `src/gui`, one field in the structured options, one menu entry

## Constitution Check

- II Local-first core: the hook in `src/ai` is a plain `std::function`; no Qt in the core. Pass.
- III Consent and no silent switch: no new request, no resend; a failed store stops the next request. Pass.
- V Focused verification: tests through the window, each with a planted fault. Pass.
- VI and VII: a song from a kept plan is labelled as an AI plan and nondeterministic; denied answers are not written; the files stay out of the song and its archive. Pass.
- Studio 2.0 "pause billable work on storage failure": FR-002 and FR-003. Pass.

Re-checked after the design: unchanged.

## Project Structure

### Documentation (this feature)

```text
specs/4802-mg-4802-paid-plan-kept/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/kept-plans.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/structured.h     # StructuredOptions::received
src/ai/provider/structured.cpp          # calls it before the checks; keptPlanFromText
include/midigenesis/shell/notifications.h, src/shell/notifications.cpp   # planKeptNotice
src/gui/kept_plans.h, kept_plans.cpp    # files, per-job collector, window
src/gui/panels.h                        # JobContext::received
src/gui/mainwindow.h, mainwindow.cpp    # Compose, end of the job, start, menu entry
src/gui/notification_area.cpp           # the notice's button
src/shell/levels.cpp, src/shell/palette.cpp, resources/ux/ia-catalogue.json   # the menu entry is known everywhere
tests/gui/test_mg4802_paid_plan_kept.cpp, tests/unit/test_structured.cpp
```

**Structure Decision**: the files and the window live together in `src/gui/kept_plans.*`; the core only gets the hook and the check of a stored text.

## Complexity Tracking

No violation.
