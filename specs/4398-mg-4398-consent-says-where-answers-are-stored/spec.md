# Feature Specification: The consent says where answers are stored (MG-4398)

**Feature Branch**: `feat/mg-4374-consent-texts`

**Created**: 2026-12-23

**Status**: On hold since 2026-12-23. The wording waits for the owner (see "Open").

**Input**: "The consent text of the studio for Claude Code gets the sentence that answers are stored as readable text. An old consent asks again
through MG-4374. The rest of the text and the sending don't change; refusing sends nothing." Ledger row MG-4398.

**The sentence in the ledger row was not true.** It named the song's folder. Every answer is stored in the program's own data folder, and never in
the song's folder. The lead ruled on 2026-12-23 that the text must be true. The owner approved this wording on the same day (passed on by the lead):

> MidiGenesis stores each answer as readable text in its own data folder on this computer, not in the song's folder; it stays there when you
> delete the song.

If a half of it turns out to be untrue, the work stops and the lead is told; the text is not changed here.

**Open: one half is untrue for the chart.** "Not in the song's folder" is true of the file with the answer. But the chart inside an answer (the
lines from BEGIN CHART to END CHART, or the whole answer when these lines are missing) is also stored in the song, word for word: when the person
applies a new song, and at once in the song's draft when the brief part writes a song. A reader found this on 2026-12-23; the lead is asking the
owner. Until then the sentence, FR-001, FR-003 and SC-002 are not settled, and this feature is not merged.

## Clarifications

### Session 2026-12-23

No person was asked by this session. Each answer is the careful and reversible default.

- Q: Where are the answers really stored? → A: In the program's data folder, under the song's internal id, on both studio ways (read in the code,
  research.md section 1). The sentence of the ledger row was corrected for this reason (FR-003).
- Q: What does "delete the song" mean, when the studio can't delete one? → A: The sentence holds for both real cases, and both are tested: **Delete**
  in the library, and deleting the song's folder outside the studio (FR-003, SC-003). The guide names both (FR-007).
- Q: Does the sentence name the exact path? → A: No. The path depends on the system; the guide gives it (FR-007).
- Q: Does the consent mention song batches? → A: No. A batch has its own approval (Edge Cases, MG-4397).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The person knows what stays on the computer (Priority: P1)

A person who is asked to allow Claude Code reads, before saying yes, that each answer stays on the computer as text that anyone who uses this
account can read, where it lies, and that it is still there when the song is gone.

**Why this priority**: today the question says what leaves the computer, but not what stays on it.

**Independent Test**: open the send window for a song without consent and read the question.

**Acceptance Scenarios**:

1. **Given** no consent for the song, **When** the person presses **Send**, **Then** the question holds the sentence, once, at the end.
2. **Given** the question, **When** the person refuses, **Then** nothing is started and nothing is sent, and no answer is stored.
3. **Given** a consent to the text without the sentence, **When** the person presses **Send**, **Then** the question appears with the sentence.

---

### User Story 2 - The sentence is true (Priority: P1)

What the sentence says holds for each action of the studio that this consent covers.

**Why this priority**: a consent to an untrue sentence is worth nothing.

**Independent Test**: a send with a stand-in for Claude Code from the studio's window for a song in a folder of its own; then look for the answer.

**Acceptance Scenarios**:

1. **Given** a consent, **When** an answer arrives, **Then** a readable file with the whole answer lies in the program's data folder.
2. **Given** the same, **When** the song's folder is searched, **Then** no file there holds the answer's text.
3. **Given** the same, **When** the song is removed from the library, **Then** the file with the answer is still there.
4. **Given** the same, **When** the song's folder is deleted, **Then** the file with the answer is still there.

### Edge Cases

- The answer becomes music in the song when the person accepts it. The song then holds the notes and the chart text of the answer, but not the
  words around the chart (see "Open").
- An answer that no file could hold in full: the panel **AI verbs** says so and asks before it is lost (MG-3939); the sentence describes the
  normal case.
- The person deletes an unused answer with **Delete the reply...**: then it is gone, because the person asked for it.
- A song batch has its own approval and stores its answers in its run folder. This consent and its sentence don't cover it.
- The studio has no command that deletes a song's folder. It removes a song from the library; the folder is deleted outside the studio.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The consent text for Claude Code MUST hold the sentence above exactly once, as its last sentence.
- **FR-002**: Every other byte of the consent text MUST stay as it was.
- **FR-003**: The sentence MUST be true for every action of the studio that asks for this consent: the tab **AI verbs** and a new song with AI.
  "Delete the song" MUST hold for **Delete** in the library and for deleting the song's folder.
- **FR-004**: A consent to the text without the sentence MUST ask again (through MG-4374).
- **FR-005**: A refusal MUST start nothing, send nothing and store nothing.
- **FR-006**: The text that is sent, the limits and the place where answers are stored MUST NOT change.
- **FR-007**: The privacy guide MUST say the same thing as the sentence, removal from the library included.
- **FR-008**: The tests MUST use a stand-in for Claude Code; no real program and no provider.

### Key Entities

- **Answer file**: the text of one answer, in the program's data folder, sorted by the song's internal id.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the consent questions for Claude Code hold the sentence once.
- **SC-002**: After one answer: exactly 1 readable file with the whole answer in the data folder, 0 files with its text in the song's folder.
- **SC-003**: After removal from the library and after deletion of the song's folder: the same 1 file, unchanged.
- **SC-004**: 0 starts, 0 sends and 0 stored answers after a refusal.

## Assumptions

- MG-4374 comes first; without it an old consent would cover the new sentence.
- "Its own data folder" is the wording a person can follow; the guide gives the exact path.
- Everyone who allowed Claude Code before is asked once more for each song. That is wanted.
- Which public page names this behaviour: `docs/guides/privacy-security.md`, sections "Text that is kept without transcripts" and "Claude Code
  (subscription)". It already names the place; it changes to say that the consent names it too and what removing a song does.
