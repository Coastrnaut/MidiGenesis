# Implementation Plan: The words of a cut-off or failed AI answer are kept and shown, not only its failure code

**Branch**: `feat/mg-5292-paid-answer-shown` | **Date**: 2026-12-28 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/5293-mg-5293-cut-answer-kept/spec.md`; starting point: MG-5292 finished on the same branch.

## Summary

For a plan, the studio window asks the plan service to keep the text of an answer that can't be used. It goes into the song in the field and
under the rules of a refused plan, and "Show refused plan" opens it. The attempt stays "failed", with its codes. What the song doesn't hold, or holds
only in part, stays in `PlanAsk::unstoredText` of MG-5292 and appears in the box. For a role, the text of an unused answer travels with the
role's provenance to the end of the run and appears in the box of the Session tab. No words of a role are written.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets); Qt 6 Widgets for the window part only.

**Primary Dependencies**: MG-5292 (`answerForThePerson`, `PlanAsk::unstoredText`, the box and its questions in both tabs). `mg_core`:
`src/orchestration/llm_song_plan.cpp`, `src/ai/provider/toolloop.cpp`, `src/orchestration/roles/role.cpp`, `src/orchestration/coordinator.cpp`,
`src/orchestration/durable_role_loops.cpp`, `src/composer/ai_song_flow.cpp`. The readers of a provider's reply: `src/ai/provider/stream.cpp`, `src/qt/claude.cpp`, `src/qt/llm.cpp`,
`src/qt/provider_factory.cpp`, `src/ai/consent/audit.cpp`; `src/ai/provider/response_isolation.cpp` (the checks for a part). Window:
`src/gui/ai_song_flow.*`, `src/gui/refused_plan_dialog.cpp`, `src/gui/composer_session.*`, `src/gui/ai_answer_box.*`.

**Storage**: the song's event of a plan result gets the optional field that refused plans have (`localOnlyDraft`), with a local draft blob, and an
optional `keptPart` (`beginning`, `earlier_plan`) when the kept text isn't the whole last answer. No new
table, event kind or schema version.

**Testing**: CTest core checks `llm_song_plan_check`, `plan_continuation_check`, `refused_plan_check`, `role_loop_resume_check`; the adapters in
`tests/qt/test_streaming_claude.cpp`, `test_response_isolation_chain.cpp` and the test of the compatible server; window cases in a new
offscreen test `test_cut_answer_kept`. Stand-in models only.

**Target Platform**: Windows x64 of record; Linux and macOS through the same code.

**Project Type**: desktop application with a Qt-free core.

**Performance Goals**: none beyond today's.

**Constraints**: the core stays Qt-free; the command line and its tests stay unchanged; no request, booking or count changes; no `else` without
braces before `emit`; no unused captures.

**Scale/Scope**: about 17 source files, 280 to 350 lines; tests 420 to 520 lines.

## Constitution Check

| Principle | Check |
|---|---|
| I. Native toolchains | C++ and CMake only. Pass. |
| II. Local-first, Qt-free core | the core hands on `std::string`s; the box is in the window part. Pass. |
| III. Safe optional integrations | nothing is sent, resent or booked; an unused answer is never applied. Pass. |
| IV. MIDI correctness | not touched. Pass. |
| V. Proportionate verification | core cases for each way and one window test; plants written as patches, not run. Pass. |
| VI. Honest claims | "held no MGL text to keep" goes; the message says what is kept and what is only in the window. Pass. |
| VII. Privacy | more of a plan's text is kept in the song; a refused-by-safety text and a raw reply never are. The words wait for the owner (P2 to P5). Pass with that condition. |
| Studio 2.0 rules | the text is stored in the save that records the outcome, before it is shown. Pass. |

Checked again after the design below: unchanged.

## Project Structure

### Documentation (this feature)

```text
specs/5293-mg-5293-cut-answer-kept/
├── plan.md
├── research.md
├── data-model.md
├── contracts/cut-answer.md  # behaviour and every sentence
├── quickstart.md
├── checklists/
└── tasks.md                 # /speckit-tasks
```

### Source Code (repository root)

```text
include/midigenesis/ai/provider.h, src/ai/provider/provider.cpp    # refusedRaw; wordsOf(text, tool calls)
src/ai/provider/stream.cpp, src/qt/{claude,llm,provider_factory}.cpp, src/ai/consent/audit.cpp   # they hand the words on
include/midigenesis/ai/response_isolation.h, src/ai/provider/response_isolation.cpp      # partMayBeKept(text)
include/midigenesis/orchestration/llm_song_plan.h, src/orchestration/llm_song_plan.cpp   # keepUnusedText, what is kept, who may repair
src/composer/ai_song_flow.cpp                                      # the note after the song was opened
src/ai/provider/toolloop.cpp and its header                        # ToolLoopResult::lastAnswer
include/midigenesis/orchestration/role.h, src/orchestration/roles/role.cpp               # Provenance::lastAnswer
include/midigenesis/orchestration/coordinator.h, src/orchestration/coordinator.cpp       # RoleOutcome::unusedAnswer
src/orchestration/durable_role_loops.cpp                           # whether the song's record holds it
src/gui/ai_song_flow.{h,cpp}, src/gui/refused_plan_dialog.cpp      # messages, the button, the reason
src/gui/ai_answer_box.{h,cpp}, src/gui/composer_session.{h,cpp}    # the box for a role's unused answers
docs/guides/ai-composer.md, docs/guides/privacy-security.md        # after the owner's yes
tests/core_standalone/*_check.cpp (four files above), tests/gui/test_cut_answer_kept.cpp (new)
```

**Structure Decision**: no new class and no second store.

## Design

1. **Which texts may be stored.** `StructuredResponse::refusedRaw` (new, false) is set in the two places of `src/qt/claude.cpp` that hand over a
   server's body as it came. A text may go into the song when the reply isn't `isolationDenied` and not `refusedRaw`. Whenever the text is a part (cut
   off, broken off or declined) or joined from parts, `ai::partMayBeKept` runs on the joined text: the size, character and instruction checks of
   `isolateResponse`, without the ones that need a whole answer (JSON, tool calls); an incomplete last character is left off, the rest is judged.
   The checks run on whole answers only today (ruling 501). Another model's answer is kept as MG-4969 does, without it (MG-5301).
   **The words must arrive first.** Eight places drop them today and put them into `refusedText` now, the tool calls after the text in the form of
   `answerForThePerson`:
   - `MessageStreamAccumulator::result()`: declined; cut inside a tool call (the text, then the tool's name and the raw part of its input); invalid tool calls.
   - `parseMessagesReply` in `src/qt/claude.cpp`: declined (not streamed).
   - `src/qt/llm.cpp`: a tool call whose arguments are cut or invalid, and invalid tool calls: the text, the calls read so far, the raw part.
   - `src/qt/provider_factory.cpp` and `src/ai/consent/audit.cpp`: the calls of a denied answer and of another model's, not only its text.
   - `arrivedText()` in `include/midigenesis/ai/stream.h` (used by `result()` and by `src/qt/claude.cpp`): the tool calls that had come when a stream breaks.
   - `normalizeResponse` in `src/ai/provider/resilience.cpp`: the tool calls of an answer that was cut off by a full context.
   What a raw part of a tool call holds is the model's own words, so `refusedRaw` stays false. Private reasoning is never in it.
   Other readers of `refusedText` show or keep more with that, each under its own rules of today: the AI verbs panel and New song (shown), the
   command line (shown), the AI actions (shown), the song's encrypted transcript when the person switched it on (redacted; none of a denied
   answer), and the notes that MG-4969 reads from another model's answer (JSON only). An answer of another model with JSON notes **and** a tool
   call gave notes before and gives none now; rare, and all of it is in the box.
2. **The switch.** `SongSessionPlanner::setKeepUnusedText(bool)`, off by default. `AiSongFlow` switches it on in one helper that makes its planner; today it is
   made in three places. Off: byte for
   byte today's records and results. That holds for the command line, whose result says that the song doesn't keep the text (MG-4131).
3. **What is kept (switch on)**, set as `out.refusedMgl` in `receive()` before `storeResult`:
   - *failed*, no whole plan before it: the cut-off part and this reply's words, joined. This covers the stop codes, a stream that broke and an answer
     that was declined after some words. Where the plan service continues a cut-off plan (not in the window), also a refused reservation, a
     lock, Cancel or a pause between the parts (the cut-off part is then the text).
   - *failed after a repair request*: `ask.rejectedText`, the plan that arrived whole; when that is empty (the first reply held no plan), this
     reply's words, or else the first reply. When the kept text is a first reply without a plan, `keptPart` stays empty, and U1 and U5 are shown.
   - *refused, the reply has no line "MGL 1" or is over 64 KiB, after a repair request*: `ask.rejectedText` too, when it isn't empty; `keptPart` is
     `earlier_plan`. The second reply stays in `unstoredText`.
   - *refused, no line "MGL 1"*, no whole plan before it: the whole reply. Two replies without a plan: the second is kept, the first is in the box, without U9.
   - over 64 KiB: the beginning, cut at a whole character, as MG-4969 does. `keptPart` is
     `beginning`; the message says so, also after the song is opened again (U13b).
   Tool calls don't occur in a plan reply; words only.
4. **Storing and reading.** `storeResult` writes the draft blob and the field also for `ProviderFailed`. `history()` reads the field for every result
   already. One function `planTextCanBeRepaired(view)`: refused, or failed with a kept text (also when this copy lacks it). `repairRefused` and the
   reading of the repair event use it; the attempt stays failed until a repair is valid. `stageRefusedFix` stays for refused plans. No whole refused
   turn is listed for a failed attempt. For a refused reply without a plan the last entry of `rejectedTurns` stays "no_plan": the attempt's
   reason code says that the check found no plan in the reply (`plan.llm.no_mgl`, `plan.llm.too_large`, `plan.llm.empty`). So what the command line prints doesn't change.
5. **What stays for the box.** `PlanAsk::unstoredText` (MG-5292) holds every reply of the question that no store holds. After a stored result:
   a usable plan empties it; otherwise it keeps what the kept text doesn't cover: all of a reply over 64 KiB, a denied or raw reply (with
   the parts before it), the part of a failed repair answer when the first plan is the kept text, or the first of two replies without a plan. With the switch off it is emptied as before.
6. **Compose with AI.** After an outcome with something in `unstoredText`, the box shows it with `storeFailed` false, `setUnused()` and one note (U6 to
   U9, chosen as in the contract, points 6 and 7). The message gets one of U1 to U4b after its words of today, also in the branches that word their own message (a lock, a rate
   limit, a request held back, Cancel). "Show refused
   plan" is offered when `planTextCanBeRepaired`. The dialog's first line is U5a for a failed attempt, then U5 or U5b
   (`earlier_plan`), and U5c for a refused one with `earlier_plan`. `flowSnapshot` adds the sentence that a refused
   plan has. "The reply held no MGL text to keep" stays for an empty reply only.
7. **The role's text.** `ToolLoopResult::lastAnswer`: the text of the last reply when the loop ends without an answer because of that reply (cut off,
   declined, wrong protocol, unusable tool call, failed with words, unusable final turn). It stays empty for `tool.loop_limit`, a budget stop and a refusal before the send.
   `askProvider` puts into `Provenance::lastAnswer` either that, or the text of a single request's reply, or of a reply that `askProvider` accepted.
   A role that takes the answer clears nothing: `roleOutcomeOf` hands the text on only when the outcome is a fallback. That covers
   answers that the role itself couldn't read, and a run that stopped at the role after a resume. Neither JSON record gets the text.
8. **Whether the song holds it.** `ai::UnusedAnswer` also says whether a safety check refused the text (`isolationDenied` with a code of contract
   point 7) or whether it is a server's raw reply (`refusedRaw`): U7 or U8. `held` is true when the run is recorded and the record of that whole reply succeeded (`r.ok` and not
   unrecorded), or when it came from the record.
9. **The Session tab.** At the end of the run's thread, where MG-5292 judges its answer, the outcomes with an `unusedAnswer`, of this stretch and of
   an earlier one whose answers the person hasn't let go, join the text of
   MG-5292; more than one: each under its role's title, with U14; the same role and text appears once. `storeFailed` is true when one of the texts is MG-5292's.
   When every text is held, the box says U10 and asks U11. The message gets U12 after MG-5292's sentences, before the outcome.
   A run without a folder, a run that can't be resumed and a free model are treated the same.
10. **Deleting, closing, the next request**: MG-5292's code, nothing new.

## Plants (patches only, in C:/GIT/MidiGenesis-tmp/spec-handover/mg-5293/, written with the code, run only after the owner's yes)

- P1: the cut-off part is left out → the core cases "cut twice" and "continuation refused" red.
- P2: `refusedMgl` isn't written for a failed attempt → the reopen case red.
- P3: a denied reply is stored → the search over the song's files red.
- P4: the status becomes "refused" → the SC-005 case red.
- P5: the switch is on by default → the command line case red.
- P6: the box gets only the kept beginning → the 64 KiB case red.
- P7: `unusedAnswer` stays empty for a network failure → the resumed case red.
- P8: the text is handed on although the answer was used → the "no box" case red.
- P9: after a failed repair the fragment replaces the whole first plan → that case red.
- P10: a part is stored without `partMayBeKept` → `brokenPartRefusedByCheck` red.
- P11: the words of a declined answer are dropped in `MessageStreamAccumulator::result()` → its adapter case red.

## Complexity Tracking

No violation.
