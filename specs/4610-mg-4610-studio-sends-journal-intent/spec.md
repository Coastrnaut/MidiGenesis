# Feature Specification: Studio sends leave a trace before they start

**Feature Branch**: `feat/night-group-1` (reworked on `feat/mg-4610-cli-intent` until 2026-12-25)

**Created**: 2026-12-24, reworked 2026-12-25, narrowed 2026-12-30

**Status**: Draft

**Input**: MG-4610 (lost work; decision 446, dialogue B; research R155 result-c row 4) and research's sweep of 2026-12-25, finding 4: the Claude Code route of the AI verbs left no
trace of a send that never ended.

**Moved to MG-4789 (lead, 2026-12-25)**: User Story 1, the journal entry of task sends (FR-001 to FR-005, FR-007 to FR-009, SC-001 to SC-003).

**Done by MG-5228 (2026-12-29)**: the trace itself. MG-5228 was built from MG-4666 and does what User Story 3 asked for. Its record, `started.jsonl`, takes the place of the
`intents.jsonl` that the branch of this feature wrote; that code is not taken over, because two records and two notices of one call would disagree. What is left here is one state that
MG-5228 doesn't know: an answer arrived, and its text couldn't be saved.

| Before | Now |
|---|---|
| FR-010, FR-011, FR-012 (a line before the start, no start without it, closed by the call's record) | MG-5228 FR-005, FR-006 |
| FR-013 (a lost call record is said) | MG-4774 FR-013, MG-4707 FR-004 |
| FR-014, FR-015 (named at the song's opening, nothing sent) | MG-5228 FR-007, FR-008 |
| FR-014, FR-018 (a call of the New song window) | ruling 450: named at the next opening of any song, not at the start of the studio |
| FR-016 (no send without a place for its record) | the studio's transport always gives the folder `projects/<song id>` or `projects/studio-song` |
| FR-017 ("Mark as seen") | MG-5228: named once; closing the notice notes that it was told |
| FR-020 (shared append) | MG-4774 |
| FR-006 (guides) | MG-5228 T011: `started.jsonl` in both guides |

## Words

- **Verb send**: an AI verb (Create, Ask, Section edit, Global change) sent from the studio window. It has no session task.
- **Text not saved**: an answer arrived whole, but its file couldn't be written. The text is only in the window.
- **Call record**: the line in `calls.jsonl` that is written when a Claude Code call has ended.

## Facts (read at ede17c2281 on 2026-12-30)

- The Claude Code route writes the answer to `replies/call-N.txt`; when that fails, nothing says so. The call record then has no `reply_path`, as for a call without any answer.
- The answer box has words for this state (owner's text 3 of MG-5231), shown when a route reports that the file could not be written. Only the Claude API route reports it. For Claude Code the box says today what it says of
  every answer that has no file: that it is lost when the window closes.
- `reply_kept` in the call record is a word already (MG-4067). A denied answer is withheld on purpose (MG-4612).

## Clarifications

### Session 2026-12-30

Writer's defaults, reversible; no question was put to a person.

- Q: Is the code of `feat/mg-4610-cli-intent` taken over? → A: No. MG-5228 is on this base with its own record, lock, notice and tests. The table above names where each requirement went.
- Q: What does a call whose text couldn't be saved leave behind? → A: `reply_saved: false` in its call record. `reply_kept` keeps its meaning.
- Q: And when neither the text nor the record can be saved? → A: Then the call has a start record without an end; MG-5228 holds the next send and names the call.
- Q: Is a text that was only partly there covered? → A: No. A failed send keeps its raw stream (MG-4067); the panel never calls a part an answer.
- Q: Is such a call named when the song is opened again? → A: Yes, once, unless the person saved the text to a file or into the song meanwhile. This needs new words (User Story 4) and waits for the owner's yes.

## User Scenarios & Testing *(mandatory)*

### User Story 3 - The panel says that the answer of Claude Code couldn't be saved (Priority: P1)

Someone sends a request with Claude Code. The answer comes, but the disk is full. The panel shows the answer and says that it couldn't be saved and is only in this window.

**Why this priority**: the answer is paid for with a part of the person's plan. Without the right words the person doesn't know that the usual file is missing.

**Independent Test**: put a file where the folder `replies` goes, send with the stand-in, read the words beside the answer and the call record.

**Acceptance Scenarios**:

1. **Given** the answer's file can't be written, **When** the answer arrives, **Then** the panel shows the text and the words that the Claude API route has for this case.
2. **Given** the same, **When** the call record is written, **Then** it holds `reply_saved: false` and no `reply_path`.
3. **Given** a send that was stopped after its answer had arrived whole, **When** the file can't be written, **Then** 1 and 2 hold too.
4. **Given** the file was written, no text came, or a check denied the answer, **When** the record is written, **Then** it has no `reply_saved`.
5. **Given** a limit of two calls, and two songs that differ only in whether the answer's file can be written, **When** the same sends are tried in both, one of them without a fresh usage reading and one over the limit, **Then** both
   give the same refusals, the same calls left and the same numbers, and Claude Code is started twice in each (FR-021).

### User Story 4 - Such a call is named once more (Priority: P2, WAITS FOR THE OWNER'S YES TO ITS WORDS)

The studio stops before the person has saved the text. When the song is opened again, the studio says once that an answer arrived and couldn't be saved.

**Independent Test**: as above; then open the song twice.

**Acceptance Scenarios**:

1. **Given** a call record with `reply_saved: false`, **When** the song is opened, **Then** the call is named once, in its own words, never as a call without a known end.
2. **Given** the person saved the text to a file or into the song, **When** the song is opened, **Then** the call isn't named.
3. **Given** any of these, **When** the song is opened, **Then** Claude Code isn't started.

### Edge Cases

- A send that failed without a whole answer has no `reply_saved`.
- A whole answer that is kept but not used exists only after the person's own stop (User Story 3, scenario 3). After a time limit or Offline a whole answer counts as the answer of a finished send (scenario 1).
- Song kinds: not applicable; no note, chord, region or track lock is involved.
- Older call records have no `reply_saved` and are never named.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-019**: When a whole answer of a Claude Code verb send came and its file couldn't be written, the call record MUST say `reply_saved: false`, and the panel MUST say at once that the text couldn't be saved and is only in this
  window. Without text, or with a text withheld on purpose, the field MUST be left out.
- **FR-021**: The feature MUST NOT start, send or resend anything and MUST NOT change a refusal, a limit or the counting of calls.
- **FR-022** (waits for the owner's yes): A call with `reply_saved: false` MUST be named once at the next opening of its song, unless the person kept the text.

### Visible wording

User Story 3 shows no new words. User Story 4, waiting for the owner:

| Where | Words |
|---|---|
| Title | A Claude Code answer that could not be saved |
| Notice | Claude Code answered this call, but the studio could not save the answer. If you did not copy it or save it yourself, it is lost. The studio did not send the call again and will not send it again by itself. |

## Success Criteria *(mandatory)*

- **SC-004**: With the answer's file blocked, 100% of the whole answers are shown with the words of FR-019 and have `reply_saved: false`; with the file written, 0 have the field; Claude Code is started exactly once per send.

### Planted faults

| Point | Test | Planted fault that turns it red |
|---|---|---|
| US3-1 | `test_verb_reply_kept` `claudeCodeAnswerNotSaved` | the lost file of a finished send isn't passed on |
| US3-3 | `test_verb_reply_kept` `stoppedWholeAnswerThatWasNotSaved` | the lost file of a stopped send isn't passed on |
| US3-2, US3-3 | `test_claude_cli_mg4067_reply_kept` | `reply_saved` left out |
| US3-4 | `test_claude_cli_mg4067_reply_kept`, `test_verb_reply_kept` (its cases of a denied answer) | `reply_saved: false` in every record, or in that of a denied answer; the panel says of a denied answer that saving failed |

## Assumptions

- MG-5228, MG-4774, MG-4707 and MG-5231 are in the base.
- Only the stand-in program is used. No real model runs.
- The ledger's acceptance text (a kill after the send, nothing resent) is met by MG-5228's test `killedCallIsNamedOnce`; `startNotSavedStartsNothing` is the refusal when the record can't be written.
