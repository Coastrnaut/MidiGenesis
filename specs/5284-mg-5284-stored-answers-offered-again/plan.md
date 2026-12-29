# Implementation Plan: A stored paid answer is offered again until the person uses or discards it

**Branch**: `feat/mg-5284-answers-offered-again` (MG-5284) | **Date**: 2026-12-28 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/5284-mg-5284-stored-answers-offered-again/spec.md`

## Summary

MG-5231 marks a stored answer used (rename to `.used.txt`) before the song holds it, offers a brought-back answer for showing and
copying only, and never offers a new song's answer. This feature adds a middle state, **taken** (`.<ms>.taken.txt`, the time it
was taken in the name), set when the person presses Apply on a brought-back answer (a fresh edit's, before its candidate is stored); the file becomes **used** only once the song holds the answer, and every opening of a
writing window resolves a taken file: held by the song → used, not held → unused again and offered, once the give-back rule allows.
At the opening a brought-back answer is only checked and shown (ruling 508, S1). A whole answer of Create, Section edit or Global
change is checked against the facts that the opening line records from now on (verb, branch, base revision, scope codes, permitted
fields, dialect; no text), without the person's sentence, which is not stored (S6); Apply then goes the normal way (preview, locks,
Apply) with no send. A new song's answers are found through a two-step `song-stored` mark that names the stored song's id (S2). A
held, saved or discarded brought-back answer gets MG-4803's kept line in the record of its own key (S4, ruling 498). F4 and F7 are
built by MG-5231 already (M1).

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang on Linux, Apple Clang on macOS)

**Primary Dependencies**: Qt 6 Widgets in `src/gui`; the Qt-free route in `src/ai` (`mg_core` never links Qt); platform helpers in
`src/core` (`platform::saveAtomic`, rename, `NamedProcessLock`, `terminateNow`, `runBounded`)

**Storage**: files only: the song's answers folder `<app data>/claude-api/projects/<key>/replies/` (outside every song), its call
record `calls.jsonl` (no text, no path), and the song's own workspace (candidates, revisions, kept chart text), unchanged in format

**Testing**: CTest; `mg_core_tests api_verb_route_check <case>` for the route (a child of `mg_core_tests` for a real stop in the
route); `mg_studio_tests` Qt tests offscreen (`QT_QPA_PLATFORM=offscreen`, timeout), with a child of `mg_studio_tests` for a window's
real stop between take and store (M6); scripted stand-in transport only, no outbound connection

**Target Platform**: Windows x64 (runs of record), Linux x64 and macOS arm64 (development)

**Project Type**: desktop application (studio) with a Qt-free core library

**Performance Goals**: resolving taken files and listing unused answers at opening reads only the song's answers folder and call
record (tens of small files); within the opening's existing 2 s window-thread budget (ruling 368)

**Constraints**: nothing sent, booked, settled or closed (FR-012); no text or path in the call record (MG-4803 FR-008); a read-only
window renames nothing; every doubt about losing leaves the answer offered, every doubt about another studio using it leaves it taken
and named (ruling 508, S3); applying twice is refused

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
| VII Provenance, privacy | The answers folder stays outside the song and out of archives; the call record gets facts (verb, branch, revision id, scope codes, field names, dialect), no text and no path; the guide's privacy page says so (T026) |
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
include/midigenesis/ai/api_verb_route.h   RequestFacts; UnusedAnswer gains key/verb/branch/facts/newSong/taken/takenAt; takeAnswer,
                                          settleTaken, giveBackTaken, newSongAnswers, markSongStoring, markSongStored
src/ai/api_verb_route.cpp                 open line facts (`brief` for the brief part); taken state; answerName knows `.<ms>.taken.txt`
                                          (forgetAnswers, answerOnDisk, giveBackNeverSent, resendRefusal, storeAnswer); resolve at
                                          opening; give-back through earliestRunningStart (MG-5277); openCallsInKey lets a booked call
                                          with a kept line go also when its file is stored (ruling 498)
src/gui/api_verb_transport.cpp/.h         passes RequestFacts to send(); keptAnswers() with the new fields; recordOutcome to the
                                          answer's key (M5)
src/gui/ai_answer_box.cpp/.h              take on Apply only; markUsed after the song holds it; Cancel and "Put aside" discard (S7)
src/gui/ai_verb_panel.cpp/.h              brought-back answer checked and shown at opening (no keep, no send); a request built from
                                          the facts without a sentence; claims by key and the answer's own name (F6, V2)
src/gui/ai_new_song_window.cpp/.h         offers new songs' answers; the two-step song-stored mark
src/gui/mainwindow.cpp                    offerUnusedApiAnswers: resolve taken files first (F7 is built by MG-5231)
src/gui/brief_editor.cpp                  the brief part's requests carry verb `brief` (M4)
tests/ai/budget/api_verb_route_check.cpp  route cases (facts, taken, resolve, give-back, new-song listing, taken name, kept line)
tests/gui/test_mg5284_answers_offered_again.cpp   window cases, offscreen, with real stops in child processes
tests/core/CMakeLists.txt, tests/qt/CMakeLists.txt   test registration
```

**Structure Decision**: the existing layout; no new library or folder.

## Design

1. **Request facts on the opening line** (FR-004, S5). `send()` takes an optional `RequestFacts`; the open line carries `verb`
   (`create|ask|section_edit|global_change|brief`), `branch` (branch id), for an edit `base_revision` (revision id), for a Section edit
   `occurrence`, `lanes` (the chart's fixed lane codes; a track name the person typed never goes in) and `ticks` (`[first,last]`), for a
   Global change `fields` (the permitted field names), for Create `dialect`. Codes and numbers only. `model` and `request_sha256` are
   on the line already and are used. An older open line without the facts reads as "facts unknown". The brief part (`ProofEPanel`)
   sends with `brief` (M4).
2. **Taken state** (FR-001, FR-002, S1). Every function names one answer by its key and its own name `api-call-<n>[-k]` (V2).
   `takeAnswer(key, answer)` first marks the studio as running (MG-5306) and refuses when it can't (N1), `NotRenamed` when the rename
   is refused (V4); for a song with a folder a failed mark or rename never stops a fresh edit's candidate being stored; then one rename `api-call-<n>[-k].txt` to `api-call-<n>[-k].<ms>.taken.txt` holds the take time in the name, never
   earlier than the mark: the later of now and the mark (N9). `settleTaken` renames taken to `.used.txt`; `giveBackTaken` is the taker's own give-back, at once
   (N2); `giveBackFoundTaken` is the give-back of a file found taken, under FR-009's rule. The panel takes a brought-back answer only
   when the person presses Apply; a fresh edit answer is taken before its candidate is stored, as today (N5). It settles only after the song holds the answer: after `flow_->keep` returns ok for a candidate, after `importChart`
   for a song with a folder, after the New song window stored the song for a song in memory. A failure gives it back (MG-5231 FR-017
   unchanged). `answerName` knows `.<ms>.taken.txt` and a taken name without a readable time (V3), so `forgetAnswers` removes it (privacy) and `answerOnDisk`, `giveBackNeverSent`,
   `resendRefusal` and `storeAnswer`'s name check see it (money) (FR-015, M2).
3. **Resolve at opening** (FR-002, FR-005, S8). In a writing window, before the offer, each unused or taken file of the song (N5) is held when a
   candidate in the song names its request (call **and** request sha256 equal; a discarded candidate counts), or, for Create, when a
   version of the song's history on the recorded branch (for a new song's Create, the main branch of the song its mark names, N3) holds the
   answer's chart byte for byte; held → settle (a taken one) or mark used (an unused one), not held → give back and offer. A new
   song's taken file found taken is given back (`giveBackFoundTaken`: the file, then the running studios, then that file renamed) only when `earliestRunningStart` (MG-5277) shows that every studio, this one included (V1), running at its
   take time has ended; when that can't be told it stays taken and the window says so (S3, ruling 508). Read-only: nothing renamed; a
   taken file is shown as taken by another window or left by a stop, never applied. The same test refuses a second keep or apply.
4. **Brought-back answer checked and shown** (FR-003, S1, S6). At the opening `showKeptAnswer` builds the request from the recorded
   facts and the song at the base revision, with no sentence and no question, and runs the chart, scope and lock checks on the stored
   text; nothing is kept or taken and the transport is not called. A check that needs the sentence (`namedPart`, the sentence's musical
   intent) is shown as not checked; that alone never turns Apply off (N7). A candidate kept from it names the opening line's call and
   sha256, never the rebuilt request's (N7). The label is
   "Answer <call> brought back"; the model named is the opening line's, else "not recorded". A changed song, a branch that isn't open
   or is gone: said beside the answer at the opening, Apply off. Apply then keeps the candidate (edit) or asks before replacing the song
   (Create) as for an answer that came now.
5. **Order** (FR-007, M3). After the check: applicable (whole, verb create, section_edit or global_change, all facts there, the branch
   is the open one (not compared for a new song's Create), for an edit the song is unchanged since its base revision, the check
   accepts it; N8) first, newest first; then whole answers with unknown facts; then answers the check refuses, with
   the reason; then Ask, declined, refused or cut-off. Only the first is put into the panel; the status line counts all.
6. **Discard** (FR-006, S7): Cancel of the result and the answer area's "Put aside" mark used (taken → used, or unused → used) and say
   where the file stays. A new Send, closing the window and closing the studio don't.
7. **Cancel after a whole answer** (FR-008): built by MG-5231 (e954205230); a guard test only (M1).
8. **New song answers** (FR-009, S2). Each `UnusedAnswer` carries the key of the record it lies in; every mark, rename and record line
   goes to that key. `newSongAnswers(folder)` lists unused or taken answers of keys whose opening lines say `no_stored_song` and whose
   `song-stored` mark isn't complete; the New song window offers the newest usable one and names the count and folder. Before storing
   the song, the window writes `projects/<key>/song-stored` as "being stored in <id>" for the key of the answer that went into the
   stored song and for its own key, and completes it after the store. At the next start an incomplete mark is resolved: the id is
   looked for in the songs folder and among the recent songs; found with the answer's chart, the mark is completed; found without
   it, or not found, the song wasn't stored and the answer is offered (N4). A Section edit or Global change of a new song is only
   shown, copied, saved or deleted (N3). Only the id stands in the mark, no path.
9. **Claims** (FR-010): a claim follows the answer (key and its own name `api-call-<n>[-k]`, V2), lives while a panel holds it and is released when the panel lets it
   go; `offerUnusedApiAnswers` skips panels of a song in memory (F7, built by MG-5231).
10. **Kept lines** (FR-014, FR-016, S4, M5, ruling 498). When a brought-back answer is held by the song, saved to a file or discarded,
    the panel writes MG-4803's line (`in_song`, `file` or `dropped`) through `recordAnswer` in the record of the answer's key; a Question
    or a declined answer gets `told` once shown (not in a read-only window, N10). No closing line is written (N6). `openCallsInKey`
    lets a booked call with such a line leave the open list also when its file is stored; its amount stays booked. `recordOutcome`
    writes to the answer's key. A plain Cancel of a fresh stored answer counts as discarding as well (FR-006): it is marked used and
    gets `dropped`, where today it gets `file` and is offered again (a reversible lead choice for the reader: one rule for Cancel).

Ruling 487 stays (Ask and declined marked once shown). Nothing sends, books or settles (FR-012).

## Complexity Tracking

None.
