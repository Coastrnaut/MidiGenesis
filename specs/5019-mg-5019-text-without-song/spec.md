# Feature Specification: A text typed without a song isn't lost at the close

**Feature Branch**: `feat/mg-5019-text-without-song`

**Created**: 2026-12-26

**Status**: Draft

**Input**: User description: "MG-5019: closing a window that never had a song loses a typed plan text or brief. Keep it in a file as MG-4942 does, say where, ask if no file can be written. Text that looks like an access key goes in no file."

## User Scenarios & Testing *(mandatory)*

A **plan text** is what a person types into the plan editor; a **brief** is what they type into the Brief panel. With a song open, MG-4942 keeps
such a text in a file of the song folder when the song can't store it. Without a song there is no such folder, and the studio closes without a
word: the text is gone.

### User Story 1 - The text is kept and the person knows where (Priority: P1)

A person starts the studio, types a plan text or a brief without opening a song, and closes the window. The text is in a file, and a message names
the file with its folder.

**Why this priority**: this is the loss.

**Independent Test**: start without a song, type both texts, close, and compare the named files with what was typed.

**Acceptance Scenarios**:

1. **Given** a window without a song and a typed plan text, **When** the person closes it, **Then** the text is in a new file, unchanged, a message
   names the file with its whole path, and the window closes.
2. **Given** a typed brief, **When** the person closes the window, **Then** the same happens with the brief.
3. **Given** a window without a song in which nothing was typed, or the typed text was deleted again, **When** it closes, **Then** no file is
   written and nothing is asked.
4. **Given** a typed text and a close that the person called off at a later question, **When** they close again without a change to the text,
   **Then** the first file is named again and no second one is written.

---

### User Story 2 - No file can be written (Priority: P1)

**Why this priority**: without the question the text would be lost as before.

**Independent Test**: let the folder refuse the file, close, and look at the question.

**Acceptance Scenarios**:

1. **Given** a typed text and a folder that takes no file, **When** the person closes the window, **Then** they are asked whether to go back or to
   close and lose the text; "Go back" is preset, and it leaves the window open with the text.
2. **Given** a typed text that looks like it contains an access key, **When** the person closes the window, **Then** no file is written, the message
   says why, and the same question is asked.

---

### User Story 3 - Windows ends the session (Priority: P2)

**Why this priority**: it is rarer, and nobody is there to answer or to read.

**Independent Test**: type a text without a song, end the session, start the studio again.

**Acceptance Scenarios**:

1. **Given** a typed text and no song, **When** Windows ends the session, **Then** the text is kept in a file without a question; a part that
   looks like an access key is replaced by "[secret]".
2. **Given** scenario 1, **When** the studio is started the next time, **Then** it says once where the text is.

### Edge Cases

- The window shows an old project file: a compiled plan is in that file when it is saved, so it isn't kept again. Any other text is kept.
- Two windows without a song close in the same second, or Windows ends the session with both open: each text gets its own file, no file is
  replaced, and the next start names both.
- The typed text was put into a song that was opened later in the same window: MG-4942 applies; this feature does nothing.
- The kept file was removed before the next start: nothing is said about it.
- The brief was opened and only looked at: it equals the empty brief, so nothing is kept.

## What is built and what waits (2026-12-31)

Built: before a window without a song closes, the person is asked about each typed plan text or brief, with "Go back" preset (FR-003, FR-006, FR-008). That meets the ledger's acceptance, "kept or asked about on close". Nothing is written, so no file can be replaced and no key can reach the disk.

Waiting for the owner: the files in `unsaved-texts` in the program's data folder (FR-001, FR-002, FR-004, FR-005, FR-007). By decision 474 a text is kept as a plain file outside a song only when the owner has decided so for that kind of text. Until then a text typed without a song is lost when Windows ends the session. The question: may the studio keep a plan text or a song brief that was typed without a song in a plain-text file in its data folder until the person deletes it?

Tests: `withoutASongThePersonIsAsked` and `withoutATypedTextNothingIsAsked` in tests/gui/test_mg4942_brief_follows_branch.cpp. Tasks T001, T006, T007, T008, T011 and T012 wait with the files.

## Clarifications

### Session 2026-12-26

Nobody could be asked in this run. Each answer is the default that was taken; each can be changed later.

- Q: Does "without a song" include a window that shows an old project file (.mgproj)? → A: Yes. Such a file holds a plan only after it was compiled into the
  piece. That one isn't kept a second time once the project is saved; every other typed text is.
- Q: Where does the file go? → A: Into the folder `unsaved-texts` beside the recovery copy. The person hasn't chosen a folder, and asking for one at
  every close would be a new question.
- Q: How does a person learn of a text that was kept when Windows ended the session? → A: The next start says it once, with the path.
- Q: Is a kept text offered again in the editor? → A: No. The file is named; an offer would be another feature.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Before a window without a song closes, the studio MUST keep a plan text or a brief that a person typed in a new file, byte for byte; a brief is kept in the form in which
  a song stores it. A plan that
  a saved project file already holds is not kept again.
- **FR-002**: The studio MUST name each file with its whole path before the window closes.
- **FR-003**: If a text can't be kept in a file, the studio MUST ask before the text is lost, with "Go back" preset.
- **FR-004**: A text that looks like it contains an access key MUST NOT be written to a file. At the end of a session it MUST be written with
  each such part replaced by "[secret]".
- **FR-005**: The studio MUST NOT replace or change an existing file, and MUST NOT write a second file for the same text in one window.
- **FR-006**: Without a typed text the close MUST stay as it is today: no file, no question.
- **FR-007**: At the end of a session nothing MUST be asked, and the next start MUST say once where a text was kept.
- **FR-008**: Nothing MUST be sent anywhere.

### Key Entities

- **Kept text**: a file with one plan text or one brief, with the kind of text and the time in its name.
- **Folder for texts without a song**: one folder on this computer, beside the studio's own recovery copy.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Of the texts typed in a window without a song, 0 are lost at a close without the person's own choice.
- **SC-002**: The kept plan text differs from the typed one by 0 bytes, and a kept brief read back has every field as typed, except for a replaced
  access key at the end of a session.
- **SC-003**: 0 files contain a text that looks like an access key.
- **SC-004**: Taking out each repair turns a test red.

## Assumptions

- The folder is `unsaved-texts` beside the recovery copy, because without a song no folder has been chosen. Reversible: one name.
- A text in the "New song" window is given up with that window's own Cancel button, and isn't part of this feature.
- When the program itself crashes, a text typed without a song is still lost: nothing is written while the person types.
- The file isn't opened again by itself: the message names it and the person can copy the text.
- The rule for what looks like an access key is MG-4498's.
