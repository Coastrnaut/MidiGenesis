# Research: MG-4260

## What the code did before this feature (read at 45f754ec7a)

| Place | Behaviour |
|---|---|
| `verb_reply.cpp`, new song | every finding with a line refuses, whatever its severity |
| `verb_reply.cpp`, edits | the number of findings before and after is compared; the ones named are taken by position |
| `ai_verb_panel.cpp`, `reply` | a refused answer leaves only its code and reason in the status line |
| `ai_verb_panel.cpp`, `applyResult` | a refused Apply clears the preview |
| `api_verb_route.cpp` | the call record holds tokens, cost and ids, never the text; text that came with a failure is dropped |
| `cli_studio_route.cpp` | writes `replies/call-N.txt`; the panel isn't told |
| `ai_new_song_window.cpp` | closes without a question; "Your reply is kept here" after a failed store, although the preview was cleared |

## Decisions

### Errors refuse, remarks don't

- **Decision**: use the severity that the chart reader already gives.
- **Rationale**: `midi-export` and the song's import use the same rule, so all three agree.
- **Alternatives considered**: allow only the drum-row remark. Rejected: every other remark would still cost a paid song.

### Which encrypted store

- **Decision**: the song's store (MG-491, Tools > Transcripts).
- **Rationale**: it is the only encrypted one. The transcripts in the AI settings (MG-179) are plain redacted text. The guide and the
  Transcripts window already promise that the text of each AI exchange is kept there; no code wrote it.
- **Consequence**: the store demands an audit row for the exchange. The row holds names, counts and fingerprints, no text. MG-4207
  writes it for every call of the studio's connection, and it is the only writer (FR-020).
- **Alternatives considered**: store without an audit row. Rejected: it needs a change of the database.

### The encrypted copy doesn't replace the question

- **Decision**: ask on closing also when an encrypted copy exists.
- **Rationale**: the studio shows only the dates and sizes of transcripts, so the person can't get the text back there. Redaction may also
  have changed the text.

### Where to ask

- **Decision**: one function decides; Send, Cancel, a Prepare that drops a usable result, the new-song window and the main window call it.
- **Rationale**: an attached song can't be exchanged in the same window (`doc.ws.attached`), so there is no other way out.
- **Alternatives considered**: a question in the widget's destructor. Rejected: too late to go back.

### What "new" means for an edit

- **Decision**: compare findings by code, message and excerpt, with their counts.
- **Rationale**: line numbers move when a pattern is copied for the edit; a plain count hides one new finding behind one that was solved.

## Tests of other features that changed

Moved here from spec.md on 2026-12-23 (reader RR: test names are no part of a specification); the text is unchanged.

### Tests of MG-3939 and MG-4046 that changed

Approved by the lead on 2026-12-23. One rule stands behind all of them: on the API route nothing is stored by itself, everything is shown,
and nothing is lost without a question. MG-4131 FR-014 (reply text is stored only with transcripts on) is the stricter promise, so it holds.
The amendments `001.md` of MG-3939 and MG-4046 say the same. "Only here" stands for the sentence of FR-010.

| Test | Before | Now |
|---|---|---|
| `refusedReply`, 3 API rows | the message names a file with the reply; closing asks nothing | no file holds the reply; the message ends with "only here"; closing asks, and "no" keeps the window |
| `refusedReply`, all rows | the text is hidden until Show | the text is shown at once (FR-007); the button hides and shows it |
| `failedCallWithText` | the part that arrived is in a file | it is shown, "only here", and in no file |
| `unreadableReply` | the message names the file | "only here", and in no file |
| `privatePartsAreOnlyInTheWindow` | a file without the personal data is written; the message says so | nothing is written; the panel says that e-mail addresses, file paths or keys are in the answer before the person saves; the saved file equals the answer; an answer without such data says that none were found |
| `unsavedReplyIsAskedAboutBeforeTheNextSend` | only when the folder can't be written | always on the API route; the question has the words of the contract |
| `savedReplyAsksNothing` | API | Claude Code with the same checks, and an API row: after the person's Save the next Send asks nothing, and when that file is gone, closing asks |
| `newSongThatCannotBeStored` | "The reply could not be saved: ..." | "only here" |
| `deleteTheReply` | API, with its file | Claude Code with the same checks, and an API row: the question says that the reply is lost; the record of the call stays |
| `archiveHoldsNoReply` | API: the file lies outside the song | API: no file at all; Claude Code: the file lies outside the song; the archive and the song hold neither |
| `briefReplyIsNamed`, 2 API rows | file named, folder button | no file, no button; the reply is offered in the brief part |
| `unsavedBriefReply` | "The reply could not be saved." | "only here" |
| `replyFileCase`, now `replyIsNotStoredCase` (`api_verb_route_check.cpp`) | each reply is in `replies/`, personal data removed | the whole text is in the answer; no file of the route holds a part of it; no `replies` folder |
| `everyReplyOfASendIsListed`, `savedReplyThatIsGone` (`test_proof_e_gui.cpp`) | "The reply could not be saved." when the text came but no file holds it | "only here" |
| `longPathWraps` (`test_proof_e_gui.cpp`) | compares the two widths | the same comparison; the answer box, which exists only without a file, is hidden before both widths are measured |

One test of MG-4048 and MG-4131 changed with FR-023 and FR-024 (lead, 2026-12-23). It runs with the real connection and a stand-in
for the AI.

| Test | Before | Now |
|---|---|---|
| `test_mg4048_verb_reply_refused`, both rows (`cutOffReplyNotUsed`, `chainRefusedReplyKept`) | the panel says "not resent"; nothing is said about the text | the panel says "nothing is resent" and ends with "only here"; the box shows the whole reply, also the refused one with the hidden character |
| the same, record | the route's records hold none of the words | no call record and no budget journal under the studio's test folder holds them; the code, usage and served model are recorded as before |

With FR-009, FR-018 and FR-027 (lead, 2026-12-23) four more expectations changed:

| Test | Before | Now |
|---|---|---|
| `droppingAsksBeforePaidAnswerIsLost`, a paid decline | closing asks nothing | closing asks |
| `routeFileIsNamed` | any file with the name counts | the file holds the answer |
| `everyReplyOfASendIsListed` | "Nothing was kept (CODE)" | "The song cannot be applied (CODE)", with the draft line and the archive |
| `briefReplyIsNamed`, Claude Code row | no answer box | the box is there and hidden; it shows itself when the file is gone and the person goes back |

Unchanged: `mainWindowAsksBeforeClosing`, `stoppedCodeSendKeepsThePlace`, and every Claude Code row except for the text being shown at once.
