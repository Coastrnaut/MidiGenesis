# Feature Specification: Drafts that are stored can be read again

**Feature Branch**: `feat/mg-5018-drafts-stay-readable`

**Created**: 2026-12-26

**Status**: Draft

**Input**: User description: "MG-5018: drafts just under 4 MiB can be stored and then not be read again, because the stored form is longer than the text (quotes, line breaks). Measure the stored form before writing and refuse there, with the text kept in the window. Drafts already stored above the limit must be readable. Show it with a test first: quotes, line breaks and non-English letters."

## User Scenarios & Testing *(mandatory)*

A **draft** is a text that the studio keeps with a branch of the song before it becomes a version: the plan text, the brief, the record of an AI
run. All drafts of a branch are stored together, as one text. In this **stored form** a quote, a backslash or a line break takes two bytes and a
control character up to six.

**The fault**: the studio measures the drafts (at most 4 MiB together), but the reader measures the stored form (also at most 4 MiB). Drafts with
many line breaks can pass the first check and fail the second. They are stored without a word. At the next opening the branch has no drafts, and
the next save stores that emptiness over them.

### User Story 1 - What the song takes, it gives back (Priority: P1)

A person writes long texts on a branch. Whatever the studio stores of them is there again at the next opening. When the studio can't store a
text, it says so while the text is still in the window.

**Why this priority**: today the text is lost silently, after the studio seemed to have stored it.

**Independent Test**: fill a branch with drafts just under the limit that consist of line breaks, quotes and non-English letters; open the song
again and compare each text.

**Acceptance Scenarios**:

1. **Given** a branch whose drafts need just less than 4 MiB in the stored form, **When** the song is closed and opened again, **Then** every draft
   is there, byte for byte.
2. **Given** drafts of less than 4 MiB whose stored form would be longer than 4 MiB, **When** the last of them is typed, **Then** it is refused
   before anything is written, the drafts stored before stay as they are, and the panel says that this text is only in the window and why.
3. **Given** drafts in non-English letters, **When** they are stored, **Then** only their bytes count: such a letter gets no longer in the stored
   form.
4. **Given** scenario 2, **When** the person closes the song, **Then** nothing that is stored changes. The file that takes the refused text at closing is MG-4942's and comes
   with it (2026-12-31: not on main yet); until then the sentence of FR-002 is the only warning.

---

### User Story 2 - Drafts from before are readable (Priority: P1)

A person opens a song in which an earlier version stored drafts above the limit. They are shown again.

**Why this priority**: these texts are still in the song; only the reader refuses them.

**Independent Test**: store such drafts as the earlier version did; open the song; compare.

**Acceptance Scenarios**:

1. **Given** the newest saved state of a branch holds drafts whose stored form is longer than 4 MiB, **When** the song is opened, **Then** every
   draft is shown as it was typed and nothing is reported as unreadable.
2. **Given** such a branch, **When** the person shortens or deletes a text, **Then** the song takes it, even while the stored form is still
   longer than 4 MiB.
3. **Given** such a branch, **When** the person types more, **Then** the text is refused as in story 1, and the stored drafts stay.

---

### Edge Cases

- The record of an AI run is one of the drafts. When it is refused, the status of the run says why and that shortening a text helps.
- A single draft longer than 1 MiB is refused as before.
- A text changes and its stored form keeps its length: it is taken, also above the limit.
- A stored text that is no draft bundle, or is longer than any version could have written: it is unreadable as before (MG-4743), its bytes stay.
- The drafts consist of control characters only (six bytes each): an earlier version could store 4 MiB of them; they are readable.
- An earlier version of the program opens the song: it reads what this version stores, because the stored form stays within the old limit. Drafts
  from before that are longer stay unreadable for it.

## Clarifications

### Session 2026-12-26

Nobody could be asked in this run. Each answer is the default that was taken; each can be changed later.

- Q: Is the limit raised or is the stored form measured? → A: The stored form is measured against the old 4 MiB. An earlier version can then
  read what this one stores.
- Q: What may a person still change in a branch that is already above the limit? → A: Everything that doesn't make the stored form longer.
  Otherwise such a branch could only be repaired by losing a text.
- Q: Are drafts brought back that an earlier version has already covered with an empty bundle? → A: No. That needs a search over older saved
  states and an offer to the person, which is another feature.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio MUST measure the stored form of all drafts of a branch before it takes a changed draft, and MUST refuse the change when
  the stored form would be longer than 4 MiB, except as FR-003 says.
- **FR-002**: A refusal MUST change nothing that is stored, MUST leave the text in the window, and MUST say that the stored form counts.
- **FR-003**: A change that doesn't make the stored form longer MUST be taken, whatever the length of the stored form.
- **FR-004**: The studio MUST read every draft bundle that an earlier version could have stored: 4 MiB of text in any characters.
- **FR-005**: The measured length MUST equal the length that is stored, byte for byte.
- **FR-006**: The limit for one draft (1 MiB of text) MUST stay as it is.
- **FR-007**: The reason of the refusal MUST keep its code, `ws.draft.limit`, so that scripts still recognise it.

### Key Entities

- **Draft**: a named text of a branch that isn't a version yet.
- **Draft bundle**: all drafts of a branch in one stored text.
- **Stored form**: the bundle as it is written, with its names and its doubled characters.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the test of the fault, 0 of the drafts that were taken are missing after the song is opened again.
- **SC-002**: For quotes, backslashes, line breaks, tabs, control characters and non-English letters, the measured and the stored length differ by 0
  bytes.
- **SC-003**: Drafts stored by an earlier version at its worst case (4 MiB of control characters) are read back completely.
- **SC-004**: Taking out each repair turns a test red.

## Assumptions

- The limit stays at 4 MiB, now for the stored form. The alternative, to raise the limit, would let this version store drafts that an earlier one
  can't read. Reversible: one number.
- An earlier version that already opened such a song stored an empty bundle over the unreadable one. This feature doesn't search older saved
  states for lost drafts; that needs its own id.
- What happens to a refused text at a switch or a close is MG-4942's; what is unreadable for other reasons is MG-4743's.
