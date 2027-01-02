# Feature Specification: The Transcripts window names the AI text that is kept unencrypted

**Feature Branch**: `feat/mg-4496-4498-audit`

**Created**: 2026-12-23

**Status**: Draft

**Input**: MG-4522: "The Transcripts window tells the truth: "nothing is ever saved unencrypted" is untrue, Claude Code's answers lie as readable text and an AI's chart stands in the song (MG-492; privacy); the test demands the false
sentence."

## The fault in this version (read on 2026-12-23, not run)

*Tools > Transcripts* explains how encrypted transcripts work and says "nothing is ever saved unencrypted". That holds for transcripts only. With transcripts on or off, every answer of Claude Code is kept as a readable
file in the application data folder, the chart that an AI wrote stands word for word in the song, and refused plans and answers are kept in the song. "Delete all" and "Delete all records" reach none of these, and the window doesn't say
so. The privacy guide does. The window's own test demands the false sentence.

## Clarifications

### Session 2026-12-23

Unattended run: each question was answered with the careful default; all are reversible.

- Q: Does the window list each file or name the kinds? → A: The kinds, each with its place (FR-002). The guide holds the full table.
- Q: Does "Delete all" delete the readable texts too from now on? → A: No. The window says that it doesn't (FR-003, FR-005).
- Q: Is the text shown only when such text exists? → A: Always. The window can't see other songs, so a silent window would mislead (Edge Cases).

### Session 2026-12-31

- Q: Research's sentences of 2026-12-25 name the answers of Claude Code only. Owner decision 474 (2026-12-28) keeps the answers of three routes as plain text. Which ones does the window name? → A: All three: Claude Code, Claude in the tab AI verbs, Claude in Generate > Compose. The other words are research's.
- Q: Where else did the program promise too much? → A: The first line of New Song with AI ("nothing is saved before that") and the "Not kept" line of "What is sent and to whom" (FR-006).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The window doesn't promise more than it does (Priority: P1)

A person opens the Transcripts window to see what the program keeps of their exchanges with an AI, and to delete it. The window tells them what the transcripts are and what else is kept as readable text that these buttons do not
delete.

**Why this priority**: the person decides about private text on the strength of this window.

**Independent Test**: open the window and read its text.

**Acceptance Scenarios**:

1. **Given** the window, **Then** it doesn't say that nothing is ever saved unencrypted.
2. **Given** the window, **Then** it names the kinds of readable text: the answers of the three Claude routes in the application data folder, and in the song an AI's chart, song plans, the notes of refused answers, findings and summaries.
3. **Given** the window, **Then** it says that this is so with transcripts off too, and that its buttons do not reach these texts.
4. **Given** the window, **Then** everything true that it said about transcripts is still there.

### Edge Cases

- A song without any AI work: the sentence speaks of what is kept when there is such text, so it stays true.
- The privacy notice is shown again once because its text changed; no consent is added, kept or withdrawn by that.
- Encryption isn't available on the computer: no transcript is kept, as before; the readable texts are kept all the same.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The window MUST NOT say that nothing is saved unencrypted.
- **FR-002**: The window MUST name the readable texts of scenario 2 with the place where each one stands.
- **FR-003**: The window MUST say that this also holds with transcripts off, and that its buttons do not reach them.
- **FR-004**: The other statements of the window MUST stay: off at first, encrypted for the account, not moved with the project, left out of exports, older copies can remain, the music isn't changed.
- **FR-005**: What is stored, and what the buttons delete, MUST NOT change.
- **FR-006**: The first line of New Song with AI MUST say that no song is saved before the person applies it and that an answer is kept as readable text in the application data folder. The "Not kept" line of the privacy summary MUST say that some texts of an AI are kept as readable text in the song.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 6 of 6 kinds of readable AI text are named (answers of the Claude routes, charts, song plans, notes of refused answers, findings, summaries), in the window and in the guide.
- **SC-002**: 0 statements of the window contradict the section "Text that is kept without transcripts" of the privacy guide.

## Assumptions

- The person's own words, such as briefs and requests for AI Regenerate, are kept too. The guide lists them; the window names them in one sentence.
- Deleting Claude Code's answers from the window would be a feature of its own.
