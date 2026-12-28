# Implementation Plan: The answer of a Claude API request of the AI verbs is stored before it is used

**Branch**: `feat/mg-5231-api-verb-answer-stored-first` | **Date**: 2026-12-27 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/5231-mg-5231-api-verb-answer-stored-first/spec.md`; starting point origin/main
06b817af03 with MG-5240 ca42fe2193 merged (c1f967a2ef).

## Summary

The Qt-free route writes every text that came back from a request that left the computer to
`claude-api/projects/<key>/replies/api-call-<n>.txt` right after the provider returns and before the budget settle, the closing
line and the return to the panel; an `answer` line in the record then marks that an answer arrived (state, stored,
SHA-256, bytes). The transport hands the file to the panel as its
`replyFile`, so the existing answer area says "The full reply is saved in <file>." and doesn't ask about losing it. Applying or
keeping the answer renames its file to `.used.txt`. The song-opening step that shows MG-4716's notice puts the newest unused
answer back into the answer area. Deleting the song's AI exchanges deletes the answers.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets); Qt 6 Widgets for the window part only.

**Primary Dependencies**: `mg_core` route `mg::ai::apiroute` (src/ai/api_verb_route.cpp, include/midigenesis/ai/api_verb_route.h),
`writeTextAtomic` and the record helpers already used there; GUI `ApiRouteVerbTransport` (src/gui/api_verb_transport.cpp),
`AiVerbPanel` (src/gui/ai_verb_panel.cpp), `AiAnswerBox` (src/gui/ai_answer_box.*), `MainWindow::showOpenApiCalls` and the
records dialog hook (src/gui/mainwindow.cpp).

**Storage**: plain files in the application data folder: `claude-api/projects/<key>/replies/`.

**Testing**: CTest `core.api_verb_route` (mg_core_tests, new case `answer_stored_first`), `test_api_verb_route` (offscreen
window test with the existing child-process kill and restart), the keyed resend test and cli.proof_d_record unchanged.

**Target Platform**: Windows x64 of record; Linux and macOS through the same Qt-free core.

**Project Type**: desktop application with a Qt-free core.

**Performance Goals**: one extra file write of at most the answer size (bounded by the output token limit) per request.

**Constraints**: core stays Qt-free; no network in tests; no new record line kinds; no text or path in a record.

**Scale/Scope**: about 9 files; core 60-90 lines, GUI 60-80 lines, tests 150-200 lines.

## Constitution Check

| Principle | Check |
|---|---|
| I. Native toolchains | C++/CMake only; no new tool. Pass. |
| II. Local-first, Qt-free core | the file write and the readers live in mg_core with std::filesystem; no Qt, no network. Pass. |
| III. Safe optional integrations | nothing sent, resent, booked or settled by this feature; opening only reads. Pass. |
| IV. MIDI correctness | not touched. Pass. |
| V. Proportionate verification | core case plus window kill test; plants written as patches (not run here, by the coordinator's order). Pass. |
| VI. Honest claims | the guide sentence that becomes untrue is named; its replacement waits for the owner's yes. Pass with a named difference. |
| VII. Privacy | answer text stored only in the application data folder, outside songs, archives and backups; deletable in the answer area and with the song's AI exchanges; no request text stored. Pass. |
| Studio 2.0 durable rules | "persist every validated musical output ... before display": this closes that gap for the API verbs. Pass. |

## Project Structure

### Documentation (this feature)

```text
specs/5231-mg-5231-api-verb-answer-stored-first/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/answer-file.md
├── checklists/requirements.md
└── tasks.md            (speckit-tasks)
```

### Source Code (repository root)

```text
include/midigenesis/ai/api_verb_route.h   # SendOutcome::answerFile, answerStored; StoredAnswer; unusedAnswers, markAnswerUsed, forgetAnswers; test seam
src/ai/api_verb_route.cpp                 # store after provider_->send, before settle and close; answer line before the close line; helpers
src/gui/api_verb_transport.cpp            # replyFile, replyFileComplete from the outcome
src/gui/ai_verb_panel.{h,cpp}             # mark used on apply and keep; showKeptAnswer for the opening step
src/gui/mainwindow.cpp                    # after showOpenApiCalls: bring back the newest unused answer; records dialog deletes answers
tests/ai/budget/api_verb_route_check.cpp  # case answer_stored_first
tests/gui/test_api_verb_route.cpp         # kill after the answer, reopen; used; deleted; not writable
```

## Design

1. **Store (core).** In `sendImpl`, right after `provider_->send(req)` returns and `out.reply` is set: when `out.reply` is not
   empty, `storeAnswer(projectDir(projectId) / "replies", id, out.reply)` makes the folder, chooses `api-call-<n>.txt` or the
   first free `api-call-<n>-<k>.txt` (k from 2), and writes it with `writeTextAtomic` to a new name only (a file that is there
   is never opened for writing). Success sets `out.answerFile` (UTF-8 path) and `out.answerStored`; failure leaves both empty and
   changes nothing else. Then the `answer` line (call, id, state, stored, sha256, bytes, at) is appended whenever text came
   back, stored or not; then settle and close as today. State: `refused` when `text` is empty and the outermost checks refused
   it; `cut_off` for a length stop or a failure with text (a cancel that broke it off is one); `whole` otherwise, also after Cancel.
2. **Order seam.** `Options::afterAnswerStoredForTest` (empty by default) runs between the store and the settle, so a test can
   read the folder and the record at that moment (the file is there, the close line is not).
3. **Readers (core).** `unusedAnswers(folder, projectId)` lists `replies/api-call-*.txt` without `.used` in the name, newest
   first (by call number, then k), with text, call id and a problem string for a file that can't be read; it writes nothing.
   `markAnswerUsed(file)` renames `X.txt` to `X.used.txt` only when the name matches `api-call-<n>[-k].txt` inside a `replies`
   folder (so a Claude Code reply file is never renamed); false on any failure. `forgetAnswers(folder, projectId)` removes the
   song's `replies` folder.
4. **Transport.** `out.replyFile = o.answerFile; out.replyFileComplete = o.answerStored;` The answer box already names the file
   and treats an answer whose file holds all its bytes as safe (no question on close or send).
5. **Panel.** At the existing moments `setApplied(true)` and `setKeptInSong(true)`, call `markAnswerUsed(answerBox_->routeFile())`
   when the transport is the Claude API one; an answer to Ask and a declined one are marked as soon as they are shown (ruling
   487). New `showKeptAnswer(text, file, callId)`: `setAnswer({text, callId, true, file})`,
   `setUnused()`, status "An answer that wasn't used is back: ..." (contract wording).
6. **Opening.** After `showOpenApiCalls(projectId)` in both opening places, `offerUnusedApiAnswers(projectId)`: reads
   `unusedAnswers`; the newest readable one goes to an AI verbs panel of that song (`songId()`); with more than one, or with unreadable ones, a status
   sentence is added after the message that is there (never in its place). Read-only: same, no rename happens anyway.
7. **Deleting.** The records dialog's `setRecordsDeleted` hook also calls `forgetAnswers`.
8. **Guide.** Not changed in this feature until the owner says yes; contracts/answer-file.md holds the proposed sentence.

## Plants (patches only, in C:/GIT/MidiGenesis-tmp/spec-handover/mg-5231/, not run by this agent)

- R1: store after the close line (order) → the core order case and the kill test red.
- R2: store skipped (out.answerFile empty) → core case and kill test red.
- R3: existing file overwritten → the "never replaced" core case red.
- R4: opening doesn't bring back → kill test red.
- R5: neither using nor showing an answer marks its file → the "used" window cases and the Ask case red (written again for the
  joined code).
- R6: forgetAnswers not called → the records-dialog case red.
- R7: renames a Claude Code reply file (pattern check removed) → the core pattern case red.
- R8: no `answer` line (or written after the close line) → the core order case and the keyed resend check of a stored call red.

## Notes from the outside reading

- AC-3 "shown first" maps to R1/R2: the panel shows only what `send` returns, as long as the transport never forwards partial
  text.
- Builds from before gate 9 read an `answer` line as damaged; their resend check refuses and nothing is sent.
- Plants for the six faults: P1 bring back under `studio-song`; P2 the pre-send check skipped; P3 the file check removed from
  the resend check; P4 newest by number only (a refused text hides a whole one); P5 no claim (two panels show it).

## Owner texts (one list; none joins before the owner's yes, ruling 467)

Wording by the outside reader (judge-5231-spec.md, first and second look) unless marked "lead"; every one is in the code
exactly as here except the guide sentence, which is not in the guide before the yes. Texts 1, 4, 5, 6 and 8 were changed on
2026-12-28 after the outside reading closeout/converge-5231-g12.md.

1. Guide sentence, docs/guides/privacy-security.md (replaces "An answer that was not used is only in the window. ... except
   when the program crashes or the power fails."):
   **An answer from the Claude API** is saved as plain text (not encrypted) before it is shown. It is in
   `claude-api/projects/<song>/replies/` in your application data folder, outside the song. The file holds the answer as
   it came, also personal data that it repeats; the program adds no key and no request to it. It stays until you delete
   it: with Delete in the answer area, or by deleting the song's AI exchanges, which deletes used and unused answers. It
   is in no song archive and no song backup. When you open the song again, the AI verbs panel shows the newest answer you
   didn't use, and you can show or copy it there; the status line says how many wait, and where. An incomplete or refused
   answer is shown once. For a song without a song folder, only the folder is named. If the folder can't be written,
   nothing is sent. If saving fails after the answer came (a full disk), the answer is only in the window, and the studio
   asks before it is lost. It is lost only if the program crashes or the power fails first.
2. Answer area, stored (existing, unchanged): "The full reply is saved in <file>." and, not used, "The full reply is saved in
   <file>. You can show or copy it below."
3. Answer area, not stored (Claude API in the AI verbs panel only; Claude Code and the brief part keep the older sentence): "This answer couldn't be
   saved and is only in this window. If the program stops or the power fails, it is lost. Save it as a file to keep it."
4. Panel status, a whole answer back: "An earlier answer from the Claude API (<call id>) that you didn't use is back. You can
   show or copy it. Nothing was sent."
5. Panel status, an answer whose state can't be told (lead): "An earlier answer from the Claude API (<call id>) that you
   didn't use is back; whether it came whole can't be told. You can show or copy it. Nothing was sent."
6. Panel status, a refused or cut-off text back: "An earlier answer from the Claude API (<call id>) is incomplete or was
   refused. It is shown once; you can show or copy it now. Nothing was sent."
7. Status line, one answer: "An earlier answer from the Claude API (<call id>) wasn't used; it is in <file>. Nothing was sent."
8. Status line, more than one, a panel shows one: "<n> earlier answers from the Claude API weren't used. The newest is shown;
   all of them are in <folder>. Nothing was sent." No panel shows one: "<n> earlier answers from the Claude API weren't used;
   all of them are in <folder>. Nothing was sent."
9. Status line, songs without a workspace: "<n> earlier answers from the Claude API of songs without a workspace weren't
   used; they are in <folder>. They aren't shown, because those songs share one record. Nothing was sent."
10. Status line, a file that can't be read: "An answer of an earlier Claude API request can't be read (<file>: <reason>).
    Nothing was sent."
11. Refusal before a send (`route.api.answer_folder_unwritable`): "the folder for this song's answers (<folder>) can't be made
    or written, so an answer couldn't be kept; nothing was sent"
12. Resend refusal, answer stored (`route.api.resend_answered`): "an answer of call <id> is stored in this song's answers
    folder, so it is not sent again; nothing was sent"
13. Resend refusal, folder can't be read (`route.api.resend_answers_unreadable`): "the folder of this song's Claude API answers
    can't be read, so call <id> may have been answered already; nothing was sent"
14. Panel, the answer was used in another window (lead): "This answer was used already in another studio window. Nothing was
    changed."
15. Question of Tools > Transcripts > "Delete all records...", a new last sentence (outside reader, second reading; the rest is
    unchanged): "The stored answers of the Claude API for this song are deleted too, also those you didn't use."

## Complexity Tracking

None.
