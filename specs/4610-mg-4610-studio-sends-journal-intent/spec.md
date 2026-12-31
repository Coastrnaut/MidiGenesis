# Feature Specification: Studio sends leave a trace before they start

**Feature Branch**: `feat/mg-4610-cli-intent`

**Created**: 2026-12-24, reworked 2026-12-25

**Status**: Draft

**Input**: MG-4610 (lost work; decision 446, dialogue B; research R155 result-c row 4) and research's sweep of 2026-12-25, finding 4: the Claude Code
route of the AI verbs writes its record after the answer. A studio that stops during such a send leaves no trace of it.

**Moved to MG-4789 (lead, 2026-12-25)**: User Story 1, the journal entry of task sends, with FR-001 to FR-005, FR-007 to FR-009, SC-001 to SC-003 and the
tasks T001 to T009, T011, T012 and T014. It doesn't fit the code as written: after the first closing a task is WaitingApproval or Failed
(src/workspace/request_journal.cpp:317, 346), and a send is only allowed for a running task (:597). The old text is in commit 4cb6e1dc69. The numbers
aren't used again here.

## Words

- **Verb send**: an AI verb (Create, Ask, Section edit, Global change) sent from the studio window. It has no session task.
- **Intent line**: one saved line that says "this call is about to start". It holds no request text.
- **Unsaved song**: the song of the window "New song with AI". It is in memory only. After a crash its id never comes back.
- **Closed call**: a readable call record names the intent's id, and no answer text was lost (FR-012).
- **Open call**: an intent line without a record. Nobody knows how it ended.
- **Text not saved**: the call has a record and an answer came, but its text couldn't be saved.

## Facts (read at integ/rolling 9c3edf840f on 2026-12-25)

- Before the start `CliStudioRoute` saves the call counter and, for a proof run of a real program only, a budget row
  (src/qt/cli_studio_route.cpp:706-757). The call's own record goes to `calls.jsonl` after the answer, and only when a project folder is set. Nobody
  looks at the result of that write, nor at the result of saving the answer file.
- The folder is never the song's folder. The panel passes an empty one (src/gui/ai_verb_panel.cpp:628, src/gui/brief_editor.cpp:707), and the transport
  uses `claude-cli/projects/<song id>` in the application data folder, or `studio-song` without an id (src/gui/cli_verb_transport.cpp:36-41).
- "New song with AI" keeps its song in memory (src/gui/ai_new_song_window.cpp:43). A saved song gets another id.
- `reply_kept` in the record is a word already (`complete_after_end`, `unused_after_cancel`, `complete_after_offline`; MG-4067).
- `RequestJournal::recordIntent` needs an open song store and a session task (src/workspace/request_journal.cpp:487). A verb send has no task, and a
  read-only song or a new-song window has no store to write to.
- `studio proof-d` refuses a `calls.jsonl` that holds a line of another schema (src/cli/studio/studio_proof_d.cpp:110).
- The Claude API route already writes an open line before each send (src/ai/api_verb_route.cpp:377). MG-4716 shows open ones at song opening.

## Clarifications

### Session 2026-12-25

Lead decisions and writer's defaults, reversible.

- Q: Is the request journal reused for verb sends? → A: no. It needs a task and a writable store (see Facts).
- Q: Which file? → A: `intents.jsonl` beside `calls.jsonl`. A second kind of line in `calls.jsonl` would stop `studio proof-d` and older versions.
- Q: What about a new song that has no folder yet? → A (lead): the intent line goes into the folder `studio-song` with the window's own song id. The
  next start of the studio names the call, before any song is opened. The call's record and answer stay in the folder of that id, as today; the
  reader finds them through the id in the line.
- Q: What happens without a song id or project folder? → A: intent, record and answer use the `studio-song` folder. No send starts without a place for its
  intent line.
- Q: How do two windows write to one file? → A (lead): with the shared append of MG-4774. No own lock around the file.
- Q: An answer came, but its text couldn't be saved? → A (lead): that is a state of its own with its own words, never "possibly charged". The record gets
  `reply_saved: false`; `reply_kept` keeps its meaning. No later step saves the text, so "Mark as seen" ends it. A text withheld on purpose
  (MG-4607) doesn't count.
- Q: How long is a call shown? → A: a call of a song at every opening of that song; a call in `studio-song` once per run of the studio. Both until "Mark as seen",
  which writes a line of its own. The line of the call stays in the file and in the list of earlier sends (MG-4727).
- Q (reread of 2026-12-25): how does that list get calls marked as seen? → A: the reader takes an option that returns them, too, each marked as seen. The notice
  doesn't use it.
- Q (same): when is a call named again? → A: a call of a saved song when that song is opened, a call in `studio-song` when the studio starts. The sentence says
  which of the two.

## User Scenarios & Testing *(mandatory)*

### User Story 2 - The guide says what a verb send keeps (Priority: P2)

**Independent Test**: read the row in docs/guides/ai-composer.md and compare it with the files of one send.

**Acceptance Scenarios**:

1. **Given** the table "What is saved and when", **When** read, **Then** its verb row names, for the Claude Code route, the intent line before the start and, after
   the end, the record line, the answer file and the stream file of a failed send, all in the application data folder.

### User Story 3 - A Claude Code verb send leaves a trace before it starts (Priority: P1)

Someone presses Send in the AI verbs tab with Claude Code. The studio dies while Claude Code works. At the next opening the studio says that this request
may have been charged. Nothing is sent again.

**Why this priority**: today nobody can see that anything was sent. The person sends again and pays twice. For a whole new song that is the most expensive send.

**Independent Test**: offscreen studio with the stand-in Claude Code, stopped after its start; start again.

```text
PATH studio-cli-intent
INPUT: New song with AI, Send; the stand-in starts and waits; the studio process is ended
SEES: after the next start, with no song opened: "1 Claude Code request may have been charged", with time, verb and model
STORED: studio-song/…/intents.jsonl holds one line for the call; no calls.jsonl names it
KILL: this is the case
NOT: a second start of the stand-in; request text in intents.jsonl; silence at the start
TEST: gui.cli_verb_intent (new, child process, offscreen)
```

**Acceptance Scenarios**:

1. **Given** a send over Claude Code, **When** the program starts, **Then** its intent line is already saved.
2. **Given** the studio is stopped after the start and before the record, **When** the song is opened, **Then** the call is named as possibly
   charged and the stand-in was started 0 more times.
3. **Given** a send that ends, with an answer or with a failure, **When** its record is saved, **Then** no open call is left.
4. **Given** the intent line can't be saved, **When** the person presses Send, **Then** no program starts and the panel says why.
5. **Given** the record can't be saved after the end, **When** the panel shows the result, **Then** it says so, an answer stays in the window, and the call is
   still open at the next opening.
6. **Given** a send without a song or folder, **When** it starts, **Then** its intent line is in the `studio-song` folder.
7. **Given** the call is still running, **When** the same song is opened in another window, **Then** the call is shown as running, not as possibly charged.
8. **Given** the person presses "Mark as seen", **When** the song is opened again, **Then** the notice doesn't name this call any more.
9. **Given** the studio is stopped during a send of "New song with AI", **When** the studio starts again and nothing is opened, **Then** the call is named.
10. **Given** an answer came and its file can't be saved, **When** the studio starts again, **Then** the call is named as one whose text arrived and couldn't be saved, not as
    possibly charged; and the panel said at once that the text is only in this window.
11. **Given** two studio programs that write to one file at the same time, **When** both have written 200 lines, **Then** 400 lines can be read.

### Edge Cases

- The counter was saved and the intent line wasn't: one number is skipped, nothing started. The number isn't used again.
- The studio dies between the intent line and the start: the call is shown as possibly charged, although nothing left. That is the safe side. The same holds
  when the disk reports a fault although the line is in the file.
- The last line of `intents.jsonl` is torn: the next line starts on a fresh line (MG-4774). An unreadable line is counted and said; it never hides the others.
- A record line that can't be read closes nothing. The call stays open.
- The person stops the send: its record closes the call. The sentence in the panel is MG-4725's and isn't changed here.
- A failed send without a complete answer: its raw stream is saved. If the stream held answer text and couldn't be saved, the text counts as not saved.
- A song opened read-only: the notice appears; "Mark as seen" writes to the application data folder, not to the song.
- A window that asks no questions shows a line in the status bar, as MG-4716 does. So does a call that is only running.
- The lock of a call can't be created: when sending, nothing starts; when reading, the call counts as open, not as running.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-006**: The verb row of the guide's table MUST be corrected, not doubled. For the Claude Code route it names the intent line, the `calls.jsonl` line, the
  answer file and, for a failed send, the stream file, all in the application data folder. The privacy guide's file table MUST name `intents.jsonl`.
- **FR-010**: Before Claude Code starts for a studio send, the studio MUST save an intent line durably: call number, own id, request hash, song id or
  `studio-song`, verb, model, time, and whether the song is unsaved. It MUST NOT hold request or answer text, keys or file paths.
- **FR-011**: If the line can't be saved, nothing MUST start. The code is `cli.intent.write`.
- **FR-012**: The call record MUST name the intent's id. A call is closed when a readable record with this id exists and one of these holds: no answer text came, its
  file was saved, or it was withheld on purpose.
- **FR-013**: The studio MUST notice when the call record can't be saved, say so, and keep an answer in the window.
- **FR-014**: When a song is opened, open calls of this song MUST be named as possibly charged, unless they are still running. Calls in the `studio-song` folder
  MUST be named at the start of the studio, before a song is opened. There MUST be one notice for both routes: MG-4716's, with a group
  "Claude Code".
- **FR-015**: Nothing MUST be sent, started or resent because of an open call.
- **FR-016**: A call without a project folder MUST use the `studio-song` folder for intent, record and answer.
- **FR-017**: "Mark as seen" MUST write a line to `intents.jsonl` and MUST NOT delete or change anything. It acts on the Claude Code group only. The Claude API
  group keeps its OK button, its count and its showing at every opening. A reader that asks for them MUST get calls marked as seen, too, with that mark, and every
  unreadable line counted.
- **FR-018**: The intent line of an unsaved song MUST go into the `studio-song` folder and hold the window's song id.
- **FR-019**: When answer text came and couldn't be saved, the record MUST say `reply_saved: false`, the panel MUST say at once that the text is only in this
  window, and the call MUST be named in its own words until "Mark as seen". Without text, or with a text withheld on purpose, the field is left out.
- **FR-020**: Lines of `intents.jsonl` and `calls.jsonl` MUST be written with the shared append of MG-4774.

### Visible wording (WAITING FOR OWNER; defaults)

| Where | Words |
|---|---|
| Notice, open | 1 Claude Code request may have been charged or counted against your plan. The studio has no record of how it ended. The studio did not send it again. |
| Notice, text not saved | Text of 1 Claude Code request arrived but could not be saved. The studio did not send it again. |
| One line of it | 25 Dec 2026 17:05, Ask, claude-opus-5-6, call 12 |
| Without a saved song | This request belonged to no saved song. |
| Still running | 1 Claude Code request is still running. |
| Button | Mark as seen |
| Not started | The studio couldn't save a record of this request, so it was not sent. Check the free space and the rights of the data folder, and whether another program uses the file. |
| Record not saved, with an answer | The answer is here, but the record of this call couldn't be saved. The studio will name this call as possibly charged when this song is opened again. |
| Record not saved, without an answer | The record of this call couldn't be saved. The studio will name this call as possibly charged when this song is opened again. |
| Both, song not saved | the same, with "when the studio starts again" at the end |
| Text not saved | The text of this answer couldn't be saved. It is only in this window: copy it or save it now. |
| Text of a failed send not saved | A part of an answer arrived, but it couldn't be saved. |
| Some lines unreadable | Some records of earlier requests can't be read. |
| "Mark as seen" couldn't be saved | This couldn't be saved. The studio names these requests again. |
| Title of the box | Earlier Claude Code requests |

## Success Criteria *(mandatory)*

- **SC-004**: In the Claude Code test, 100% of starts have a saved intent line; 100% of stopped sends are named at the next opening or start; 0 starts
  follow from opening; 0 open calls remain after finished sends; request text is found 0 times in `intents.jsonl`; two programs lose 0 of 400 lines.

### Planted faults of User Story 3

Logs: C:/GIT/MidiGenesis-tmp/spec-uncertain/planted/.

| Point | Test | Planted fault that turns it red |
|---|---|---|
| US3-1, FR-010 | `test_claude_cli_intent` (the line is in the file while the stand-in runs) | The line written after the end |
| US3-2, FR-014, FR-015 | `test_cli_verb_intent` | The line left out |
| US3-3, FR-012 | `test_claude_cli_intent` | The record without the id |
| US3-4, FR-011 | `test_claude_cli_intent` (folder that can't be written) | The write result ignored |
| US3-5, FR-013 | `test_claude_cli_intent` | The result of writing the record ignored, as before |
| US3-6, FR-016 | `test_claude_cli_intent` | Nothing written without a folder, as before |
| US3-7 | `test_claude_cli_intent` | The lock not looked at |
| US3-8, FR-017 | `test_cli_verb_intent` | "Mark as seen" writes nothing |
| US3-9, FR-018 | `test_cli_verb_intent` | The unsaved song's line in its own folder |
| US3-10, FR-019 | `test_claude_cli_intent` | `reply_saved` left out |
| US3-10, FR-019 (panel) | `test_verb_reply_kept` | The panel's sentence about the text left out |
| US3-5, FR-013 (panel) | `test_verb_reply_kept` | "when this song is opened again" for an unsaved song, too |
| FR-017 (reader) | `test_claude_cli_intent` | Calls marked as seen left out although asked for |
| US3-11, FR-020 | `test_claude_cli_intent` (two programs) | An append without the lock |

### Who owns what

| Feature | Owns |
|---|---|
| MG-4610 (this) | Trace before a Claude Code verb send (intent line), closing it, and the state "text not saved" |
| MG-4789 | Task sends in the request journal |
| MG-4774 | The shared append: one lock per file, a fresh line after a torn one |
| MG-4716 | Open calls of the Claude API route and the notice at opening; this feature adds a group to it |
| MG-4725 | The state and sentence of a send that ended without a result; its record closes the call |
| MG-4727 | The list of earlier sends; it reads `intents.jsonl`, too |
| MG-4607 | What is kept with transcripts off. When it withholds a text on purpose, the record gets no `reply_saved` |
| MG-1228, MG-4646 | The identity log of settings per call; it has no song and no outcome |

## Assumptions

- MG-4716 isn't in integ/rolling yet. This feature brings the notice with one group; whichever of the two joins second puts both groups into one notice.
- MG-4774 joins first, or with this feature.
- Only the stand-in program is used. No real model runs.
