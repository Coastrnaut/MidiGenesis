# Implementation Plan: A paid answer counts as kept only once it was kept (Claude API verbs)

**Branch**: `feat/mg-4803-paid-answers-kept` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4803-mg-4803-paid-answer-kept/spec.md`

## Summary

The route's closing line gets the field `answer` (`arrived` or `none`). A new line kind `answer` records how the answer was
kept. The answer box of the AI panels already knows every way in which an answer becomes safe or is dropped (MG-4260); it tells
its owner once, and the owner passes it to the transport that sent the call, which writes the line. The reopening notice of
MG-4716 gets one more group from the same read of the record.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: Qt 6 Widgets for the panels; none in the record code (mg_core, Qt-free)

**Storage**: `claude-api/projects/<key>/calls.jsonl`, appended durably as today; no new file

**Testing**: CTest: `ai.api_verb_route.*` style core cases in `tests/ai/budget/api_verb_route_check.cpp`, window cases in
`tests/gui/test_mg4803_paid_answer_kept.cpp`; scripted stand-in only, Qt offscreen

**Target Platform**: Windows x64 of record; Linux and macOS build the same code

**Project Type**: desktop app with a Qt-free core library

**Performance Goals**: one appended line per answer; the New song scan reads each project's record once when that window is made and at the studio's start

**Constraints**: no request, no booking, no text of an answer or a path in the record; MG-4716's notice unchanged for open calls

**Scale/Scope**: one core file pair, the answer box, two panels, the transport seam, the window's notice

## Constitution Check

*GATE: passed before research and again after the design.*

- **I Native toolchains**: no platform code added. Pass.
- **II Local-first, offline**: nothing contacts a provider; reading and marking are local. Pass.
- **III Safe optional integrations**: no resend, no fallback, no automatic settling (FR-007). Pass.
- **IV MIDI correctness**: no song data changes. Pass.
- **V Proportionate verification**: each requirement has a test and a plant that turns it red. Pass.
- **VI Honest claims**: the notice says that there is no record of keeping, not that the text is certainly lost. Pass.
- **VII Privacy**: the record holds ids, a way and times; no text, no path (FR-008). Pass.

## Project Structure

### Documentation (this feature)

```text
specs/4803-mg-4803-paid-answer-kept/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/answer-line-and-notice.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/api_verb_route.h   # AnswerNotKept, OpenCallsRead::answersNotKept, recordAnswer, newSongAnswersNotKept
src/ai/api_verb_route.cpp
src/gui/ai_answer_box.h/.cpp              # signal kept(call, way), told once per answer
src/gui/ai_verb_transport.h               # answerKept (default: nothing); the song's mark is ruling 450's setSongStored
src/gui/api_verb_transport.h/.cpp         # remembers the song of each call; writes the line
src/gui/ai_verb_panel.h/.cpp              # passes the box's signal to the sending transport
src/gui/brief_editor.h/.cpp               # the same for the boxes of the brief part
src/gui/mainwindow.h/.cpp                 # the notice, its status line, the `told` lines; the New song variant
src/gui/studio_shell.cpp                  # calls the New song variant when it makes that window (the start calls it in mainwindow.cpp)
tests/ai/budget/api_verb_route_check.cpp, tests/gui/test_mg4803_paid_answer_kept.cpp
```

**Structure Decision**: the record code stays in mg_core beside MG-4716's reader; the panels only report.

## Join for gate 13 (2026-12-28)

On c7e3200f22 (MG-5231 and ruling 450 in): one mark for a song without a folder (`no_stored_song`, send's `songStored`); an
answer stored by MG-5231 is not named (FR-015); the call stays open until its closing line (FR-011), except a booked call whose answer was kept, dropped or told (ruling 498); the start names only
answers (FR-013); the resend keeps MG-5231's answer-file check and reader 5's cost-record check, which already refuses a booked
call (T034).

MG-5277 (FR-016): in `src/ai/api_verb_route.cpp`, at the song opening that shows MG-4716's notice, under the cost limit lock
(`takeLimitLock`, which every send holds from `reserveAndDispatch` to its opening line): read the song's journal and record;
for each dispatched reservation of an `api-call-<n>` that no line of the record names, with no answer file and older than the
start of every running studio (`markStudioRunning`: a file `<folder>/running/<start ms>-<token>.run` and a named lock held
while the process lives, made by each send right before its reservation), while neither file has a damaged or newer line,
settle it `NotSent` with 0 once (`giveBackNeverSent`); the window then names it in the notice or its status line. A lock that
isn't free, a read-only window, a missing record or anything that can't be told leaves everything as it is (ruling 495). Plant:
the same with the opening line present turns `reserve_without_record` red.

Ruling 494: `storeAnswer` appends MG-5231's answer line through `lineOfCall`.

## Complexity Tracking

No violations.
