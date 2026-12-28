# Implementation Plan: A paid answer that nothing can store is shown, and nothing closes over it without asking

**Branch**: `feat/mg-5292-paid-answer-shown` | **Date**: 2026-12-28 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/5292-mg-5292-paid-answer-shown/spec.md`; starting point 35bed319c2
(feat/mg-4688-4871-lost-work, which holds MG-5231, MG-4707, MG-4708's read-back and gate 12's tip).

## Summary

The program still holds the answer when the song refuses it. The durable loop hands its text to the composer session, and the plan
service leaves the text in the plan question. Each of the two tabs gets one `AiAnswerBox`, the box of MG-4260 and MG-5231. It shows the
text as "couldn't be saved", copies and saves it. The box's own question (`mayDrop`) runs before the next request to a model and before
the studio closes.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets); Qt 6 Widgets for the window part only.

**Primary Dependencies**: `mg_core`: `src/ai/provider/toolloop.cpp` (`ToolLoopResult::unrecordedAnswer`),
`src/orchestration/durable_role_loops.cpp` (`onNotRecorded`), `src/orchestration/llm_song_plan.cpp` (`SongSessionPlanner::receive`).
Window: `src/gui/ai_answer_box.*`, `src/gui/composer_session.*`, `src/gui/ai_song_flow.*`, `src/gui/mainwindow.cpp` (`closeEvent`).

**Storage**: none. The text is in memory only (FR-007).

**Testing**: CTest `core.role_tool_loop_resume`, `core.llm_song_plan` and `core.plan_continuation` (or the names that these checks have);
a new offscreen window test `test_unstored_paid_answer`; changed expectations in `test_run_controls_stop_sends`. Stand-in models only.

**Target Platform**: Windows x64 of record; Linux and macOS through the same code.

**Project Type**: desktop application with a Qt-free core.

**Performance Goals**: none beyond today's; one copy of an answer in memory per failure.

**Constraints**: the core stays Qt-free; no request, booking or file is added; no `else` without braces before `emit`; no unused captures.

**Scale/Scope**: about 9 source files, 180 to 230 lines; tests 300 to 380 lines.

## Constitution Check

| Principle | Check |
|---|---|
| I. Native toolchains | C++ and CMake only. Pass. |
| II. Local-first, Qt-free core | the core hands on a `std::string`; the box is in the window part. Pass. |
| III. Safe optional integrations | nothing is sent, resent or booked; the question comes before the consent question. Pass. |
| IV. MIDI correctness | not touched. Pass. |
| V. Proportionate verification | core cases and one window test over both places; plants written as patches, not run. Pass. |
| VI. Honest claims | "That answer is lost" and "it is not shown" go; the box says that the text is only in the window. Pass. |
| VII. Privacy | no new store. The private reasoning is never in the text. New privacy words wait for the owner. Pass. |
| Studio 2.0 rules | billable work stays paused while saving fails (MG-4707); an uncertain request isn't sent again. Pass. |

Checked again after the design below: unchanged.

## Project Structure

### Documentation (this feature)

```text
specs/5292-mg-5292-paid-answer-shown/
├── plan.md
├── research.md              # decisions, and the further places found
├── data-model.md
├── contracts/lost-answer.md # behaviour and every sentence
├── quickstart.md
├── checklists/
└── tasks.md                 # /speckit-tasks
```

### Source Code (repository root)

```text
include/midigenesis/ai/provider.h, src/ai/provider/provider.cpp   # answerForThePerson(response)
src/ai/provider/toolloop.cpp                                      # a failed reply with text is kept too
include/midigenesis/orchestration/durable_role_loops.h, src/orchestration/durable_role_loops.cpp   # onNotRecorded hands the text on
include/midigenesis/orchestration/llm_song_plan.h, src/orchestration/llm_song_plan.cpp             # PlanAsk::unstoredText
src/gui/composer_session.{h,cpp}                                  # keeps the texts of the run, the box, the question, the messages
src/gui/ai_song_flow.{h,cpp}                                      # the same for the plan question
src/gui/mainwindow.{h,cpp}                                        # closeEvent asks both tabs
tools/repo_check/data/ux/capability-map.md                        # the box's controls in two more places
docs/guides/ai-composer.md                                        # guide words, after the owner's yes
tests/core_standalone/role_loop_resume_check.cpp, llm_song_plan_check.cpp, plan_continuation_check.cpp
tests/gui/test_unstored_paid_answer.cpp (new), test_run_controls_stop_sends.cpp
```

**Structure Decision**: no new class. The two controllers hold the text; the two panels hold the box.

## Design

1. **The text (core).** `std::string answerForThePerson(const StructuredResponse&)`: `text`, or `refusedText` when `text` is empty; then for
   each tool call an empty line, its name, and its input as JSON on the next line. `contentBlocks` is never read. Only words: exactly the
   bytes that came.
2. **The tool loop.** `oneCall` keeps `unrecordedAnswer` for every reply whose `answerForThePerson` isn't empty, also a failed one. The
   usage stays as MG-4708 has it: it is added only for `r.ok`, so no money figure changes here.
3. **The hand-over.** `onNotRecorded` becomes `void(const UnrecordedAnswer&)` with `role`, `reply` (as today), `text`, `mock` and `used`. `used` is
   true for a request without tools: `sendRecorded` then gives the answer to the run all the same. The read-only look
   (`rolesAskedAgain`) still clears the callback.
4. **The composer session.** `NotRecorded::lostAnswers` becomes a list of `{role, text, mock, used}`; `any()` and the stop of the run stay.
   - Another model's answer: `KeepOther` gets the request's role (`StructuredRequest::role`). When `keepOtherModelAnswer` fails, the text goes
     into the same list; a read-only folder counts as a failure instead of a silent success; a song without a folder
     stays as today. The run stops then, as for any unrecorded answer, so that "nothing more was sent" is true. The same role and text is entered once.
   - In `finishRefresh`, before the message is made: entries with `used` and at least one proposal of that role made by the provider in this
     run are dropped (FR-002). What is left with text becomes `unstoredAnswer_` = `{text, title of the roles, paid}`. One entry: its
     text alone. More: each under a line with its role's title.
   - `ComposerSessionPanel` puts the box above the status label. `refreshViews` calls `setAnswer({text, "session-" + run id, paid, "", true})`,
     `setUnused()` and `setCopyNote` (whose answer it is) once per new `unstoredAnswer_`. Deleting it in the box empties the service's too.
   - Question: `setAnswerDropCheck(std::function<bool()>)` on the service; the panel sets `box_->mayDrop(Leave::Send)`. `start()` asks when
     `params_.useProvider` and not resuming, right after the check whether saving works; `resumeRun()` asks beside the check of
     MG-5022. False: status "Nothing was sent. The earlier reply is kept above." and nothing else happened. Without a panel nothing asks.
   - `unstoredAnswer_` is emptied just before `runAsync()` of a start or a resume with a model; an offline start and the decision about a
     plan leave it.
5. **The plan service.** `PlanAsk::unstoredText`. `receive()` sets it at its start to the cut-off part and this reply's text
   (`answerForThePerson`), and empties it when it returns a step: a stored result, or a recorded repair with the rejected text beside it. A
   recorded continuation keeps the first part, because the record doesn't hold it. So after an error, or an exception, it is what no
   store holds.
6. **Compose with AI.** `onReply` calls one helper for both receives. It catches `std::exception` as the command line does (MG-4363). On
   an error it takes `ask_->unstoredText`, ends the question as today, and tells W3 or W4 (contract). `AiSongFlowPanel` puts the box above its
   status label. `clearedToSend` asks after the check for a busy flow and before the brief is saved. The text is emptied where `ask_` is
   set for a new question.
7. **Closing.** `ComposerSessionPanel::mayLoseAnswer()` and `AiSongFlowPanel::mayLoseAnswer()` return `box_->mayDrop(Leave::Close)`. `closeEvent` calls
   them after the AI actions and before `mayLoseSessionAnswer()`, not when Windows ends the session. The tab with the box is brought
   to the front first. Go back: "Not closed: an answer of the AI is only in this window."
8. **Another song.** Nothing to do: neither panel is bound to the song shown. `begin()` and `followShownSong()` don't touch the box; a
   test holds that.

## Plants (patches only, in C:/GIT/MidiGenesis-tmp/spec-handover/mg-5292/, written with the code, run only after the owner's yes)

- P1: the loop drops the text (`onNotRecorded` with an empty text) → the Session case red.
- P2: `unstoredText` isn't set → the plan cases red.
- P3: the first part of a continued plan is left out → the continuation case red.
- P4: `closeEvent` doesn't ask → the closing cases red.
- P5: a start with a model doesn't ask → the "new request" cases red.
- P6: an answer with a listed change is shown too → the FR-002 case red.

## Complexity Tracking

No violation.
