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

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The window doesn't promise more than it does (Priority: P1)

A person opens the Transcripts window to see what the program keeps of their exchanges with an AI, and to delete it. The window tells them what the transcripts are and what else is kept as readable text that these buttons do not
delete.

**Why this priority**: the person decides about private text on the strength of this window.

**Independent Test**: open the window and read its text.

**Acceptance Scenarios**:

1. **Given** the window, **Then** it doesn't say that nothing is ever saved unencrypted.
2. **Given** the window, **Then** it names the four kinds of readable text: Claude Code's answers in the application data folder, an AI's chart in the song that uses it, refused song plans, and refused answers.
3. **Given** the window, **Then** it says that this is so with transcripts off too, and that its buttons do not reach these texts.
4. **Given** the window, **Then** everything true that it said about transcripts is still there.

### Edge Cases

- A song without any AI work: the sentence speaks of what is kept when there is such text, so it stays true.
- Encryption isn't available on the computer: no transcript is kept, as before; the readable texts are kept all the same.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The window MUST NOT say that nothing is saved unencrypted.
- **FR-002**: The window MUST name the readable texts of scenario 2 with the place where each one stands.
- **FR-003**: The window MUST say that this also holds with transcripts off, and that its buttons do not reach them.
- **FR-004**: The other statements of the window MUST stay: off at first, encrypted for the account, not moved with the project, left out of exports, older copies can remain, the music isn't changed.
- **FR-005**: What is stored, and what the buttons delete, MUST NOT change.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 4 of 4 kinds of readable text are named.
- **SC-002**: 0 statements of the window contradict the section "Text that is kept without transcripts" of the privacy guide.

## Assumptions

- The person's own words, such as briefs and requests for AI Regenerate, are kept too. The guide lists them; the window speaks of what an AI wrote.
- Deleting Claude Code's answers from the window would be a feature of its own.
