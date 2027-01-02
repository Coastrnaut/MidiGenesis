# Feature Specification: an over-long prompt typed in the new-song wizard comes back on reopening

**Feature Branch**: `fix/closeout-windows-2`

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4932: "An over-long prompt typed in the new-song wizard is stored in the settings but can't be read back, so the text is lost on reopening." AC-1: "a planted over-long prompt comes back on reopening, whole". Found in the Windows closeout while MG-1077's kept draft was checked.

## The fault

The new-song wizard keeps what the person typed when they press Next or Cancel or close it, so that the next opening shows
it again. A description may have at most 16 KiB. The wizard keeps a longer one as well, but refuses to read it back. It
then opens empty and says that the kept draft could not be read. The next Next, Cancel or close writes the empty form over
the kept text. A long description that somebody pasted or wrote is then gone, although they only had to shorten it.

The same happens to every other text of the form that is over its limit: a title, a mood, a folder, a line of the instruments
or a line of the constraints. These limits count bytes, and the title and mood fields count characters, so a title in Greek,
Cyrillic or Japanese passes the field and is refused when it is read back.

## Clarifications

### Session 2026-12-25

Answered with documented defaults by the build agent; each can be changed later.

- Q: Should the wizard stop somebody from typing more than the limit instead? → A: No. Cutting a pasted text loses its end without a word; the refusal at Next stays, and the text stays.
- Q: Which words tell the person about a restored text over its limit? → A: The recovery catalogue's present cause and action ("A field is longer than its limit or is not valid text. Shorten that field and continue."). No new sentence.
- Q: How long may a restored text be? → A: No limit of the wizard's own; the reader takes up to 64 MiB, the program's general limit for one text record.
- Q: When may a kept draft that can't be read be replaced? → A: Once a field differs from what the wizard showed when it opened.
- Q: What if the restored draft also names a provider that is no longer set up? → A: Both are said, the limit first.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The long description is still there (Priority: P1)

A person pastes a long text into the description of a new song. Next refuses it as too long. They close the wizard and open
it again later.

**Why this priority**: this is the fault; the person loses their own writing.

**Independent Test**: type a description over the limit, press Next, close the wizard, open a new one on the same settings
and compare the texts.

**Acceptance Scenarios**:

1. **Given** a description of 16,385 bytes or more was typed and the wizard was closed, **When** the wizard is opened again,
   **Then** the description field holds the same text, whole, and every other field shows what was kept. (Planted: the text is
   refused when read back.)
2. **Given** scenario 1, **When** the wizard opens, **Then** the status line says that a text is longer than its limit and
   what to do, and holds no code; the code is in the tooltip, the spoken description and the log.
3. **Given** scenario 1, **When** the person presses Next without shortening the text, **Then** the wizard stays on the page,
   says why, and keeps the text. **When** they shorten it and press Next, **Then** the wizard goes on.
4. **Given** a description far over the limit (1 MiB), **When** the wizard is opened again, **Then** scenario 1 holds.

### User Story 2 - The other texts over their limit (Priority: P2)

A person writes a title of 128 Japanese characters, or pastes a very long line into the instruments or the constraints.

**Why this priority**: the same loss by the same cause, but rarer.

**Independent Test**: keep a draft with each of these texts over its limit and open the wizard again.

**Acceptance Scenarios**:

1. **Given** a title, mood, folder, instrument line or constraint line over its limit was kept, **When** the wizard is opened
   again, **Then** that field shows the same text and the other fields show what was kept. (Planted: the title is refused.)
2. **Given** more instrument or constraint lines than allowed were kept, **When** the wizard is opened again, **Then** all
   lines are there.

### User Story 3 - A draft that really can't be read isn't overwritten by looking at it (Priority: P2)

The kept draft is damaged, or a later version of the studio wrote it. The person opens the wizard, sees that it starts empty
and closes it.

**Why this priority**: today just opening and closing the wizard destroys the kept text.

**Independent Test**: put a damaged draft into the settings, open and close the wizard, and compare the stored text.

**Acceptance Scenarios**:

1. **Given** a kept draft that can't be read, **When** the wizard is opened and closed or cancelled with nothing changed,
   **Then** the stored text is the same, byte for byte. (Planted: the empty form is written over it.)
2. **Given** the same draft, **When** the person types something and closes the wizard, **Then** the new text is kept and
   comes back on reopening.

### Edge Cases

- The kept draft is exactly at the limit: it comes back and the status line says nothing.
- Several texts are over their limits: all come back; the status line names the cause once.
- A text is over its limit and the kept provider is no longer set up: the status line says both, the limit first.
- The kept draft was written by an earlier version of the studio with an over-long text: it comes back too, because the kept
  form is unchanged.
- The kept draft has a wrong schema, an unknown field, a missing field or an unknown provider record: refused as today.
- The studio is stopped while the wizard is open after Next: the text kept at Next comes back.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The wizard MUST show a kept draft with every text as it was kept, also when a text is over its limit, for the
  title, description, mood, folder, instrument lines and constraint lines, and for more lines than allowed.
- **FR-002**: When a restored text is over its limit, the status line MUST show the recovery catalogue's cause and action for
  a field over its limit, without a code. The tooltip, the spoken description and the log MUST hold the code.
- **FR-003**: The limits themselves MUST stay: Next refuses a text over its limit with the words it uses today, keeps the
  text, and no song is made from it.
- **FR-004**: A kept draft that can't be read for another reason MUST be refused as today, and its stored text MUST stay
  unchanged until the person changes a field of the wizard.
- **FR-005**: The kept form MUST NOT change: a draft within the limits gives the same stored bytes, and a draft that an
  earlier version kept is read by the same rules.
- **FR-006**: Every other reader of a brief (the stored brief of a song, brief files, the command line, history) MUST refuse
  the same texts as today.
- **FR-007**: Nothing is sent and no file other than the wizard's own settings is written by keeping or restoring a draft.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Descriptions of 16,385 bytes and of 1 MiB come back with 0 changed characters (today: both lost).
- **SC-002**: 6 of 6 texts over a limit (title, description, mood, folder, instrument line, constraint line) come back
  (today: 0 of 6).
- **SC-003**: Opening and closing the wizard on a damaged draft changes 0 bytes of the stored text (today: it is replaced).
- **SC-004**: 0 changes in the stored bytes of drafts within the limits and in what the other readers of a brief refuse.

## Assumptions

- Extends MG-448 (the wizard and its kept draft) and MG-1077 (the words of the refusals). No new words are needed: the
  catalogue has the cause and action for a field over its limit.
- MG-1077's test drove two of its codes through this very fault (a kept draft over its limit). With this feature the wizard
  restores the draft and shows the same words, so those cases stay driven, with the draft restored instead of refused.
- Line ends in a description come back as the text field shows them, as today.
- Out of scope: raising a limit; keeping several drafts; the description of the start screen and of the Brief tab.
