# Feature Specification: The consent says where answers are stored (MG-4398)

**Feature Branch**: `feat/mg-4374-consent-texts`

**Created**: 2026-12-23

**Status**: Draft

**Input**: "The consent text of the studio for Claude Code gets the sentence that answers are stored as readable text. An old consent asks again
through MG-4374. The rest of the text and the sending don't change; refusing sends nothing." Ledger row MG-4398.

**The approved words.** The owner approved them on 2026-12-23 ("yes, approve the sentence", passed on by the lead):

> MidiGenesis stores each answer as readable text in its own data folder on this computer; it stays there when you delete the song. The song
> itself can also contain parts of an answer, such as the chart, even before you accept them.

They replace two earlier versions. The ledger row named the song's folder as the place of the answers; that was untrue. The version that the owner
approved at 09:41 on the same day ended with "on this computer, not in the song's folder; it stays there when you delete the song." A reader found
that the song also holds the chart of an answer, so "not in the song's folder" could mislead.

If a part of these words turns out to be untrue, the work stops and the lead is told; the text is not changed here.

## Clarifications

### Session 2026-12-23

No person was asked by this session. Each answer is the careful and reversible default.

- Q: Where are the answers really stored? → A: In the program's data folder, under the internal id of the song that was open at the send, on both studio
  ways (read in the code, research.md section 1). In the window **New song with AI** that is a temporary song; the saved song has another id. The chart of an answer is also stored in the song (research.md section 2).
- Q: Which parts of an answer are in the song before the person accepts them? → A: The chart that **Write** puts into a draft, the brief it was written
  from (also when the AI filled it in), and a changed section or a changed whole song that waits as a candidate. A new song from the tab **AI verbs** puts nothing into the song
  before **Apply** (FR-009).
- Q: What does "delete the song" mean, when the studio can't delete one? → A: The sentence holds for both real cases, and both are tested: **Delete**
  in the library, and deleting the song's folder outside the studio (FR-003, SC-003). The guide names both (FR-007).
- Q: Does the sentence name the exact path? → A: No. The path depends on the system; the guide gives it (FR-007).
- Q: Does the consent mention song batches? → A: No. A batch has its own approval (Edge Cases, MG-4397).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The person knows what stays on the computer (Priority: P1)

A person who is asked to allow Claude Code reads, before saying yes, that each answer stays on the computer as text that anyone who uses this
account can read, where it lies, that it is still there when the song is gone, and that the song can hold parts of it.

**Why this priority**: today the question says what leaves the computer, but not what stays on it.

**Independent Test**: open the send window for a song without consent and read the question.

**Acceptance Scenarios**:

1. **Given** no consent for the song, **When** the person presses **Send**, **Then** the question holds the approved words, once, at the end.
2. **Given** the question, **When** the person refuses, **Then** nothing is started and nothing is sent, and no answer is stored.
3. **Given** a consent to the text without these words, **When** the person presses **Send**, **Then** the question appears with them.

---

### User Story 2 - The words are true (Priority: P1)

What they say holds for each action of the studio that this consent covers.

**Why this priority**: a consent to an untrue sentence is worth nothing.

**Independent Test**: a send with a stand-in for Claude Code from the studio's window for a song in a folder of its own; then look for the answer.

**Acceptance Scenarios**:

1. **Given** a consent, **When** an answer arrives, **Then** a readable file with the whole answer lies in the program's data folder.
2. **Given** a new song in the answer, **When** the person applies it, **Then** the song in its folder holds the chart word for word, and nothing
   of the answer before that.
3. **Given** the same, **When** the song is removed from the library, **Then** the file with the answer is still there.
4. **Given** the same, **When** the song's folder is deleted, **Then** the file with the answer is still there.
5. **Given** a brief, **When** the AI writes a song from it with **Write**, **Then** a draft of the song holds the chart before the person accepts it.
6. **Given** a brief that the AI filled in, **When** the AI writes the song from it with **Write**, **Then** the draft holds this brief before the
   person accepts anything; of a brief of 12 KB or more only its fingerprint.

### Edge Cases

- The answer becomes music in the song when the person accepts it. The song then holds the notes and the chart text of the answer, but not the
  words around the chart. An answer without the lines BEGIN CHART and END CHART that is a whole song is kept whole.
- An answer that no file could hold in full: the panel **AI verbs** says so and asks before it is lost (MG-3939); the sentence describes the
  normal case.
- The person deletes an unused answer with **Delete the reply...**: then it is gone, because the person asked for it.
- A song batch has its own approval and stores its answers in its run folder. This consent and its sentence don't cover it.
- The studio has no command that deletes a song's folder. It removes a song from the library; the folder is deleted outside the studio.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The consent text for Claude Code MUST hold the approved words exactly once, at its end.
- **FR-002**: Every other byte of the consent text MUST stay as it was.
- **FR-003**: The approved words MUST be true for every action of the studio that asks for this consent: the tab **AI verbs** and a new song with AI.
  "Delete the song" MUST hold for **Delete** in the library and for deleting the song's folder.
- **FR-004**: A consent to the text without the sentence MUST ask again (through MG-4374).
- **FR-005**: A refusal MUST start nothing and send nothing, and MUST store no answer and no consent. A record without text (a line in
  `outcomes.jsonl`, the send's entry in a draft) names the refusal.
- **FR-006**: The text that is sent, the limits and the place where answers are stored MUST NOT change.
- **FR-007**: The privacy guide MUST say the same thing as the approved words, removal from the library included.
- **FR-008**: The tests MUST use a stand-in for Claude Code; no real program and no provider.
- **FR-009**: Tests MUST show what the song itself holds of an answer: before **Apply**, after it, and in the draft of **Write**, with the brief
  that the AI filled in. Of a brief of 12 KB or more the draft holds only a fingerprint.

### Key Entities

- **Answer file**: the text of one answer, in the program's data folder, sorted by the internal id of the song that was open at
  the send.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the consent questions for Claude Code hold the approved words once, at the end.
- **SC-002**: After one answer: exactly 1 readable file with the whole answer, in the data folder. After **Apply** the song holds 100% of the chart's
  bytes and 0 of the words around it.
- **SC-003**: After removal from the library and after deletion of the song's folder: the same 1 file, unchanged.
- **SC-004**: 0 starts, 0 sends and 0 stored answers after a refusal.
- **SC-005**: The rest of the question is byte for byte as before (contracts/consent-text.md); the sent text, the limits and
  the place of the answers are as before; 0 tests start the real program.

## Assumptions

- MG-4374 comes first; without it an old consent would cover the new words.
- "Its own data folder" is the wording a person can follow; the guide gives the exact path.
- Everyone who allowed Claude Code before is asked once more for each song. That is wanted.
- Which public page names this behaviour: `docs/guides/privacy-security.md`, sections "Text that is kept without transcripts" and "Claude Code
  (subscription)". It already names the place; it changes to say that the consent names it too and what removing a song does.
