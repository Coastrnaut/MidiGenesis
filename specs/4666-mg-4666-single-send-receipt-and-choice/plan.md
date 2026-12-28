# Implementation Plan: The person decides about a Claude API request with no known outcome

**Branch**: `feat/mg-4666-single-send-receipt-and-choice` | **Date**: 2026-12-27 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4666-mg-4666-single-send-receipt-and-choice/spec.md`

## Summary

The keyed resend of the Claude API route (MG-1364) and the notice of open requests (MG-4716) are there; no window leads from one to the other. This feature adds a small list window
with two choices: closing writes one `decision` line into the song's `calls.jsonl`; asking again arms the AI panel, whose next send goes through the route's `resend()` instead of `send()`.
No budget journal is written by a decision.

## Background facts with code places (609765cd20)

| Fact | Place |
|---|---|
| `resend()` is declared, checked and tested; nothing in `src/gui`, `src/cli` or `src/mcp` calls it | `include/midigenesis/ai/api_verb_route.h:205-213`; `src/ai/api_verb_route.cpp:1090` (`resendRefusal`), `:1241` |
| The open line holds id, call, model, key label, `request_sha256`, `resend_key`, reservation, `worst_micros`, journal; no words of the request | `src/ai/api_verb_route.cpp:1260-1282` |
| A cancel, a broken connection and a server error settle as uncertain (held) and close the line | `src/ai/api_verb_route.cpp`, `sendImpl` after the send |
| `resendRefusal` refuses every closed call | `src/ai/api_verb_route.cpp:1100-1125` |
| Known events of the record; any other counts as a newer version's line | `src/ai/api_verb_route.cpp:71` |
| The notice: groups and state of each reservation; one OK button | `openCallsInKey` `:561`, `reopenNoticeText` `:730`; `src/gui/api_verb_transport.cpp:71` |
| The notice is shown by the window after opening | `src/gui/mainwindow.cpp:1977-2005` |
| The panel sends through a transport, on a worker thread | `src/gui/ai_verb_panel.cpp`, `confirmSend`; `src/gui/api_verb_transport.cpp`, `send` |
| The status bar counts attempts of the song's spending record, not this record | `src/gui/ai_connection_wiring.cpp:88-103` |

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets (window part only)

**Primary Dependencies**: none new

**Storage**: the song's `claude-api/projects/<key>/calls.jsonl` in the studio's data folder: one new event, `decision`

**Testing**: CTest: `core.api_verb_route` (extended), `test_uncertain_request_choice` (new, offscreen, scripted provider), the AI panel's and notice's own tests

**Target Platform**: Windows x64 of record; Linux and macOS build the same code

**Project Type**: desktop application with a Qt-free core

**Performance Goals**: the list reads the record once when it opens and after each decision

**Constraints**: `src/ai` stays Qt-free; no outbound connection in tests; no older program is started

**Scale/Scope**: two core files, one new window (two files), four changed window files, two test files, the guide; about 3 hours

## Constitution Check

| Principle | Result |
|---|---|
| II Offline core | The rule, the reading and the line are in `src/ai`; no Qt there |
| III Safe integrations | An uncertain request goes out again only after the person's press, its yes and Send. No provider is changed. Consent and limits are those of a first request |
| V Proportionate checks | Seven planted faults, two user paths, one new test program |
| VII Privacy | No words of a request or answer and no path are stored |
| Studio 2.0 (save before requests) | Link line and open line are written before the send, as today |

After design: no violation. No entry in Complexity Tracking.

## Design

### Core (`api_verb_route.h`, `api_verb_route.cpp`)

1. `readCalls`: `decision` joins the known events.
2. `openCallsInKey`: a call with a `decision` line, or named by `resend_of` on an open line, is dropped from `calls`. It stays in `listed`, so its held amount doesn't count as "unlisted".
   This ends the mark "sent again by you" of MG-4716. Its two test places (`api_verb_route_check.cpp:999`, `:1198`) change with it; the text and the field stay for a link line without a new open line.
3. `uncertainCallsOf(folder, projectId)`: the calls of `openCallsOf` plus the closed ones: closing line `failed` or `cancelled` with `usage_reported` false, no `answer` line, no decision, not asked again, and the
   reservation not released (settled uncertain, or charged at its reserve as MG-5240 does for a server error). The call that this route is sending at the moment is left out. The part of `openCallsInKey` that finds the state of a reservation becomes a function that both use. Each entry says whether it can be asked again, and if not, why.
4. `closeCallRecord(folder, projectKey, callId)`: appends the `decision` line. The condition is checked under the file's lock with the callback form of `appendRecordLine`, as the link line does today.
   Codes: `route.api.decision_not_open` (answered, decided or asked again meanwhile, or no such call), `route.api.record_unwritable`.
5. `resendRefusal`: a closed call passes when it is one of point 3's closed ones. A decided call is refused with `route.api.resend_not_uncertain`. Everything else stays.
6. `SendOutcome` gets `unknownOutcome`: the request left, no usage was reported and no text came. It doesn't look at how the amount was booked.

### Window

1. `src/gui/uncertain_requests_window.{h,cpp}`: a dialog with a table and three buttons. It gets the folder and the project id, and a callback for "Ask again". It never builds a route.
2. `showOpenCallsNotice` gets an optional second button "Decide…"; the test sink gets no button and stays as it is. `MainWindow::showOpenApiCalls` opens the list after it.
3. Tools > "Requests with no known outcome…" after "Transcripts…".
4. `AiVerbPanel::askAgainFor(call)`: shows a line with "Don't ask again" and gives the call id and key to the next request. It ends with the send, with that button, with another song or
   with another transport. `VerbRequest` isn't changed: the pair goes to the transport through a new virtual `setAskAgain(id, key)`, which only the Claude API transport uses, for one send.
5. After a reply with `unknownOutcome` the panel adds its sentence and the link "Decide…" (the existing link bar).
6. The guide, both "Interrupted work" parts, and the table row of the AI verbs in it.

### Order of the writes when asking again

reservation of the new request > link line (`resend`) > open line of the new request (with `resend_of`) > send > closing line. The old request counts as decided from the open line on.
A stop between the reservation and the open line leaves the new amount held without an entry (spec, Edge Cases): too much is counted, never too little.
A stop before the open line leaves the old one listed, with nothing sent; the link line alone means "used" and refuses a second try with the same key (as today). Then the entry can only be closed, and says why.

## Project Structure

```text
include/midigenesis/ai/api_verb_route.h, src/ai/api_verb_route.cpp
src/gui/uncertain_requests_window.h, .cpp         (new)
src/gui/api_verb_transport.h, .cpp; ai_verb_transport.h; ai_verb_panel.h, .cpp; mainwindow.h, .cpp
tests/ai/budget/api_verb_route_check.cpp          (extended)
tests/gui/test_uncertain_request_choice.cpp       (new)
docs/guides/ai-composer.md
```

**Structure Decision**: the core keeps the record and its rules; the window only shows and asks. The generated lists (UI inventory, interface index, test audit) go in the last commit.

## Order with other work

- MG-5240 is on main since gate 11 (6ce317f03b). Then MG-5231 (`feat/mg-5231-api-verb-answer-stored-first`), then MG-4803 (`feat/mg-4803-paid-answers-kept`), then this one: all four change
  `src/ai/api_verb_route.cpp`, and the rule "an answer came" reads the `answer` line that MG-5231 writes.
- MG-4538 and MG-5223 touch none of these files. MG-4647 (`feat/mg-4647-4692-4695-money`) shares only `src/gui/mainwindow.cpp`.

## Complexity Tracking

No violation.
