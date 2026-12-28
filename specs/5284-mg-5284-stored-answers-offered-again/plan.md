# Implementation Plan: A stored paid answer is offered again until the person uses or discards it

**Branch**: `feat/mg-5284-answers-offered-again` (MG-5284) | **Date**: 2026-12-28 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/5284-mg-5284-stored-answers-offered-again/spec.md`

## Summary

MG-5231 marks a stored answer used (rename to `.used.txt`) before the song holds it, offers a brought-back answer for showing and
copying only, and never offers a new song's answer. This feature adds a middle state, **taken** (`.taken.txt`), set where today's
take-for-use renames; the file becomes **used** only once the song holds the answer, and every opening of a writing window resolves a
taken file: held by the song → used, not held → unused again and offered. A brought-back whole answer of Create, Section edit or
Global change runs through the panel's normal reply path (chart check, locks, preview, Apply) with no send, using request facts that
the opening line records from now on (verb; for an edit the base revision and bars). The New song with AI window offers the answers
of new songs that were never stored. Discard marks used; claims of a stored answer last as long as a panel holds it; an Ask,
declined, refused or cut-off answer never stands in front of an applicable one.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang on Linux, Apple Clang on macOS)

**Primary Dependencies**: Qt 6 Widgets in `src/gui`; the Qt-free route in `src/ai` (`mg_core` never links Qt); platform helpers in
`src/core` (`platform::saveAtomic`, rename, `NamedProcessLock`, `terminateNow`, `runBounded`)

**Storage**: files only: the song's answers folder `<app data>/claude-api/projects/<key>/replies/` (outside every song), its call
record `calls.jsonl` (no text, no path), and the song's own workspace (candidates, revisions, kept chart text), unchanged in format

**Testing**: CTest; `mg_core_tests api_verb_route_check <case>` for the route (child processes of the test binary for real stops);
`mg_studio_tests` Qt tests offscreen (`QT_QPA_PLATFORM=offscreen`, timeout), scripted stand-in transport only, no outbound connection

**Target Platform**: Windows x64 (runs of record), Linux x64 and macOS arm64 (development)

**Project Type**: desktop application (studio) with a Qt-free core library

**Performance Goals**: resolving taken files and listing unused answers at opening reads only the song's answers folder and call
record (tens of small files); within the opening's existing 2 s window-thread budget (ruling 368)

**Constraints**: nothing sent, booked, settled or closed (FR-012); no text or path in the call record (MG-4803 FR-008); a read-only
window renames nothing; every doubt leaves the answer offered (offering twice is safe, losing it isn't; applying twice is refused)

**Scale/Scope**: four verbs, one answers folder per song key, a handful of unused answers per song

## Constitution Check

| Principle | How this plan meets it |
|---|---|
| I Native toolchains | C++/CMake only; no new language, no Python |
| II Local-first, offline, deterministic core | No outbound connection; the route stays Qt-free and network-free in what this adds; tests use the scripted stand-in |
| III Safe optional integrations | Never sends, resends or books (FR-012); no silent switch; consent and cost paths untouched |
| IV Verified MIDI correctness | A brought-back answer goes through the same chart check and locks as a fresh one |
| V Proportionate, honest verification | Each FR has a test that stops a real process at the planted point; plants as patches |
| VI Honest claims | The status line names what is offered and where; no answer is called applied unless the song holds it |
| VII Provenance, privacy | The answers folder stays outside the song and out of archives; the call record gets facts (verb, revision id, bar numbers), no text |
| Studio 2.0 | One workspace service; apply/keep are its atomic commits; stale revision refusal for edits (`candidate.stale`) |

Gate: passes. No violation to justify.

## Project Structure

### Documentation (this feature)

```text
specs/5284-mg-5284-stored-answers-offered-again/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/stored-answer-offer.md
├── checklists/requirements.md
└── tasks.md            (speckit-tasks)
```

### Source Code (repository root)

```text
include/midigenesis/ai/api_verb_route.h   RequestFacts; UnusedAnswer gains verb/base/bars/newSong/taken; takeAnswer, settleTaken,
                                          giveBackTaken, newSongAnswers, markSongStored
src/ai/api_verb_route.cpp                 open line facts; taken state; resolve at opening; new-song listing; cut-off state (F4)
src/gui/api_verb_transport.cpp/.h         passes RequestFacts to send(); keptAnswers() with the new fields
src/gui/ai_answer_box.cpp/.h              takeForUse renames to taken; markUsed after the song holds it; Discard marks used (F3)
src/gui/ai_verb_panel.cpp/.h              brought-back answer through the reply path (no send); resolve at opening; claims (F6)
src/gui/ai_new_song_window.cpp/.h         offers new songs' answers; markSongStored when the song is stored
src/gui/mainwindow.cpp                    offerUnusedApiAnswers: resolve taken files first; never a New song panel (F7)
tests/ai/budget/api_verb_route_check.cpp  route cases (facts, taken, resolve, new-song listing, F4)
tests/gui/test_mg5284_answers_offered_again.cpp   window cases, offscreen, with real stops in child processes
tests/core/CMakeLists.txt, tests/gui/CMakeLists.txt   test registration
```

**Structure Decision**: the existing layout; no new library or folder.

## Design

1. **Request facts on the opening line** (FR-004). `send()` takes an optional `RequestFacts{verb, baseRevision, bars}`; the open line
   carries `verb` (`create|ask|section_edit|global_change`) and for an edit `base_revision` (revision id) and `bars` (`[first,last]`).
   No text. An older open line without them reads as "facts unknown".
2. **Taken state** (FR-001, FR-002). `takeAnswer(file)` renames `api-call-<n>[-k].txt` to `.taken.txt`; `settleTaken` renames taken
   to `.used.txt`; `giveBackTaken` renames taken back. The panel takes where it took for use (before keep / importChart), and settles
   only after the song holds the answer: after `flow_->keep` returns ok for a candidate, after `importChart` for a song with a folder,
   after the New song window stored the song for a song in memory. A failure gives it back (FR-017 of MG-5231 unchanged).
3. **Resolve at opening** (FR-002, FR-005). In a writing window, before the offer, each `.taken.txt` of the song is held when a
   candidate in the song names its request (`call_record`) or, for Create, when the song's newest kept chart text equals the answer's
   chart; held → settle, not held → give back and offer. Read-only: nothing renamed; a taken file is shown as "taken by another
   window or stopped" and not applied. The same test refuses a second keep or apply (FR-005).
4. **Brought-back answer applied** (FR-003). `showKeptAnswer` builds the panel's request from the facts and the open song, then feeds
   the stored text into the reply path as a result that was not sent (`VerbSendResult` with `broughtBack`); the transport is not
   called. An edit whose `baseRevision` is not the song's head is refused with `candidate.stale`'s words; facts unknown → shown,
   copied, saved, deleted only, with the reason.
5. **Order** (FR-007). `unusedAnswers` sorts: applicable (whole, known facts, Create/edit) first, newest first; then whole answers with
   unknown facts; then Ask and declined; then refused or cut-off. Only the first is put into the panel; the status line counts all.
6. **Discard** (FR-006): `Choice::Discard` marks used (taken → used, or unused → used) and says where the file stays.
7. **Cancel after a whole answer** (FR-008): the answer state is `whole` when the text ended with the model's own stop, also after a
   Cancel; `cut_off` only when it didn't.
8. **New song answers** (FR-009). `newSongAnswers(folder)` lists unused or taken answers of keys whose opening lines say
   `no_stored_song` and that hold no `song-stored` mark; the New song window offers the newest and names the count and folder.
   `markSongStored(folder, key)` writes `projects/<key>/song-stored` (empty, atomic) when the New song window stores the song.
9. **Claims** (FR-010): a claim lives while a panel holds the answer and is released when it lets the answer go, not at the next
   opening; `offerUnusedApiAnswers` skips panels of a song in memory (F7).

Ruling 487 stays (Ask and declined marked once shown). MG-4803's kept lines are unchanged: settling writes no line.

## Complexity Tracking

None.
