# Feature Specification: The status bar keeps room for a short notice

**Feature Branch**: `feat/mg-5359-status-notice-room`

**Created**: 2026-12-29

**Status**: Draft

**Input**: MG-5359 (lead ruling 546, 2026-12-29): the short notice in the status bar is cut off from 150 % text size on. MG-535 FR-006 asks
that "a short notice MUST fit the bar at every size on a 1280-pixel-wide window"; nobody had measured the notice itself.

## Clarifications

### Session 2026-12-29

Autonomous run: documented, reversible defaults of the agent, not the owner's approvals.

- Q: How much room may a notice take? → A: At most half of the bar; a longer one is in the tooltip, as before.
- Q: Which fields may step aside? → A: Only status texts without a button: backup, free space, transport, in this order. The autosave field shows only a failure, so it stays.
- Q: May a field step aside while it warns? → A: No. "Autosave failed", "Backup failed" and too little free space stay.
- Q: May the AI button shorten to "AI" while approvals wait? → A: No (lead ruling 551, 2026-12-30). One or more approvals waiting count as a warning: the button keeps its
  full text, for example "AI: 1 to approve".
- Q: How long may a field be aside? → A: Ten seconds for each notice, and never while it has the keyboard focus.
- Q: Do the short words of the fields also end after ten seconds? → A: No. They stay as long as the notice; their full texts are in the tooltips.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Read a short notice at large text (Priority: P1)

A person with low vision works at 150, 200 or 225 % text. They save, and the status bar says "Saved version 12." They can read the whole
sentence without pointing at the bar.

**Why this priority**: Today one or two letters are visible. A notice is often the only visible answer to what the person just did.

**Independent Test**: On a window 1280 pixels wide, show "Saved version 12." at 100, 150, 200 and 225 % and compare the width of the text with
the room before the first field of the bar.

**Acceptance Scenarios**:

1. **Given** 150 % text and a song without a folder, **When** the bar says "Saved version 12.", **Then** the whole sentence fits before the first field.
2. **Given** 225 % text, where the short words of the fields alone leave too little room, **When** the notice appears, **Then** some fields step
   aside and the whole sentence fits.
3. **Given** 100 % text with enough room, **When** the notice appears, **Then** no field changes.

---

### User Story 2 - The fields come back (Priority: P1)

The bar's fields say whether the work is saved, whether music plays and where the backup stands. A person must not lose them because of a notice.

**Why this priority**: Many notices stay until the next one. Without a limit, a field would be gone for hours.

**Independent Test**: Show a notice that makes a field step aside; look at the bar after the notice ends, after ten seconds, and when the field
gets the keyboard focus.

**Acceptance Scenarios**:

1. **Given** a field that stepped aside, **When** the notice ends, **Then** the field is back with the words it would have without a notice.
2. **Given** a field that stepped aside and a notice that stays, **When** ten seconds have passed, **Then** the field is back; the notice is still
   the bar's tooltip and accessible description.
3. **Given** a field that stepped aside, **When** it gets the keyboard focus, **Then** it is shown at once and stays while it has the focus.
4. **Given** a failed backup, a failed autosave or too little free space, **When** a notice needs the room, **Then** that warning stays.
5. **Given** any notice, **When** fields step aside, **Then** the save status, the version branch, the note of an own profile and every button stay.
6. **Given** one or more approvals that wait for the person, **When** a notice needs the room, **Then** the AI button keeps its whole text, for
   example "AI: 1 to approve".

### Edge Cases

- A notice longer than half of the bar gets half of the bar. The whole text is the bar's tooltip and accessible description, as before.
- A new notice while fields are aside: the ten seconds start again and the room is worked out for the new text.
- A field that its owner hides or shows while it is aside keeps the owner's choice.
- So many fields that stepping aside is not enough: the notice gets what is left; nothing else disappears.
- A screen reader still finds a field that is aside, with its name and description, and Tab still reaches it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: While a notice is shown, the bar MUST keep free the width of its text, at most half of the bar's width.
- **FR-002**: The bar MUST first use the short words of its fields, in the order they have today, and only as many as needed.
  The AI button MUST NOT use its short word while one or more approvals wait: that counts as a warning, as a failed backup or too little free space does.
- **FR-003**: If that is not enough, status fields MUST step aside one at a time until the notice fits, in this order: backup, free space, transport.
  No other field steps aside, and none does while it shows a warning (failed autosave, failed backup, too little free space, approvals waiting on the AI button).
- **FR-004**: A field that stepped aside MUST come back when the notice ends, after ten seconds, or when it gets the keyboard focus. The short
  words of FR-002 stay as long as the notice; the AI button gets its full text back with the next refresh of the AI activity that finds an approval waiting.
- **FR-005**: A field that is aside MUST stay reachable with Tab and keep its name and description for a screen reader.
- **FR-006**: Without a notice the bar MUST look exactly as it does today, with one exception: the AI button does not shorten while approvals wait (FR-002).
- **FR-007**: The bar MUST still settle (MG-5287): left alone, it is laid out at most 5 times in one second.
- **FR-008**: The save status MUST keep its full text at every size (MG-535 FR-005).

### Key Entities

- **Notice**: the sentence at the left of the status bar.
- **Field**: a permanent part of the bar at its right, with a full text and sometimes a short one.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: At 100, 150, 200 and 225 % on a 1280 pixel wide window, 100 % of the width of "Saved version 12." is visible.
- **SC-002**: 0 fields stay aside after the notice ended or after ten seconds.
- **SC-003**: 0 changes of the bar when no notice is shown and no approval waits.
- **SC-004**: While at least one approval waits, 100 % of the AI button's text is shown, with and without a notice, from the next refresh of the
  AI activity that finds the approval (FR-004).

## Assumptions

- "Short" means no wider than half of the bar.
- Ten seconds are enough to read a sentence of that length; the tooltip keeps it afterwards.
- No new words appear in the program, so there is nothing for the owner to approve.
- Nothing is sent, stored or logged; songs, playback and display scaling do not change.
- Out of scope: what the notices say, a second line in the bar, and bars whose fields are too wide even without a notice.
