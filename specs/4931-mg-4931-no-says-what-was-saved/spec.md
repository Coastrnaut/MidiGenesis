# Feature Specification: No says what was saved (MG-4931)

**Feature Branch**: `feat/mg-4929-4931-named-losses`

**Created**: 2026-12-25

**Status**: Draft

**Input**: User description: "answering No to the promote question changes nothing; waiting edits aren't stored by a No. If storing them is on
purpose, the question says so."

## Background

In Run controls and in the A/B panel, the studio saves waiting edits before it asks whether to promote or accept a draft. That is on purpose:
the question is about exact versions of the song and the draft (MG-4737 FR-010). When the person then answers No, a new version is in the song,
but the studio says "main is unchanged" or "Nothing was changed".

## Clarifications

### Session 2026-12-25 (autonomous default, recorded as a reversible decision)

- Q: Is the save moved after the answer, or does the question say so? → A: The question says so. Without the save, the question would describe
  a song without the person's newest edits, and the promotion would then be refused as stale. The edits would be saved a moment later in any
  case, and saving them loses nothing (FR-001, FR-002).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The person knows what No does (Priority: P1)

A person edits a note and presses Promote at once. The question says that the edit was saved. No keeps the saved edit and takes nothing from
the draft.

**Why this priority**: an answer that says "unchanged" while there is a new version is untrue.

**Independent Test**: an edit that waits, the question, the answer No.

**Acceptance Scenarios**:

1. **Given** a waiting edit, **When** Promote is pressed in Run controls, **Then** the question says that the latest edits were saved as a
   version before it; **When** the answer is No, **Then** the song has the edit, nothing of the draft, and the answer says that the edits stay
   saved.
2. **Given** the same in the A/B panel, **When** the answer is No, **Then** the same holds.
3. **Given** a waiting edit that was saved for the question, **When** the answer is Yes but the song or the draft has changed meanwhile,
   **Then** the refusal says that the latest edits stay saved.
4. **Given** variations made from an older version and a waiting edit, **When** "Use variant" is refused because the song has changed, **Then**
   the text says that the edits stay saved, and does not say that nothing was changed.
5. **Given** no waiting edit, **When** the answer is No, **Then** question and answer are as before, and there is no new version.

### Edge Cases

- The edits cannot be saved: no question is asked, as before (MG-4132).
- After the save, the promotion is refused before or after the question: the refusal does not say that the song is unchanged.
- "Promote candidate" in the menu saves only after Yes; it needs no such sentence.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When waiting edits were saved for the question, the question MUST say so, and say that after No they stay in the
  song and nothing is taken from the draft.
- **FR-002**: The answer No MUST take nothing from the draft and MUST NOT save anything further.
- **FR-003**: After such a save, no answer or refusal MUST claim that the song is unchanged; it MUST say what stays. This also
  holds for the refusal of "Use variant" in the variations list, which saves waiting edits first and asks nothing.
- **FR-004**: Without waiting edits, all texts MUST be as before.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 2 of 2 places the question and the answer No name the saved edits.
- **SC-002**: After No, the song differs from before only by the person's own edits.
- **SC-003**: With today's texts put back, the test fails.

## Assumptions

- "Waiting edits were saved" means that a version was stored at that moment, not that edits were waiting.
- The end of the question is a proposal of the outside judge; the owner still has to see it.
- New visible wording is listed for the owner.
