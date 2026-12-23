# Feature Specification: MG-4136 The offline way from a brief to a plan follows a length given in the text

**Feature Branch**: `fix/brief-faults`

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "The offline way from a brief to a plan follows a length given in the text. A length written only in the text
('90 seconds', '3 minutes', '32 bars') is ignored today, so the plan keeps the default 20 bars (intro 4, verse 8, chorus 8). AC-1 a brief
with a length in bars or minutes (or seconds) gives a plan of that length, within one section's rounding, and the plan names it [planted:
today's fixed 20 bars]; AC-2 without a length the plan is as today and says that the length is a default. Stored briefs replay unchanged."

## Clarifications

### Session 2026-12-22

Nobody was asked (autonomous run); each answer is the recommended default and can be changed later.

- Q: Which "N bars" phrases state the song's length? → A: "N bars", "N bar" or "N-bar", unless the next word is "of", "each", "per"
  or a part of a song (intro, verse, chorus, bridge, outro, solo, fill, break, loop, phrase, section, part); N is 1 to 2048.
- Q: What is "one section's rounding"? → A: at most one bar per section of the plan, counted in bars (a length in seconds is turned into
  bars at the plan's tempo and metre first).
- Q: Where does a stored brief's note name the unused length? → A: In the note stored briefs without a reading field already get
  (`reading_note`, "read as when it was stored: ..."), as one more difference: `its plan keeps the default length, not "90 seconds"`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A length written in the text is the plan's length (Priority: P1)

A person writes "a calm piano piece, 90 seconds" (or "3 minutes", or "32 bars") and leaves the length field empty. The offline plan
made from that brief has that length, and the plan says the length came from the brief.

**Why this priority**: today every such plan has the same 20 bars; the length the person asked for is lost without a word.

**Independent Test**: make the offline plan of new briefs whose text states a length in seconds, minutes and bars, on the studio's song
command, and compare the plan's length with the stated one.

**Acceptance Scenarios**:

1. **Given** a new brief with the text "a calm piano piece, 90 seconds" and no length field, **When** its offline plan is made, **Then**
   the plan lasts 90 seconds within one section's rounding and its length row reads "90 s" and "kept".
2. **Given** a new brief with the text "a slow jazz tune, 3 minutes", **When** its offline plan is made, **Then** it lasts 180 seconds
   within one section's rounding and its length row names 180 s.
3. **Given** a new brief with the text "a 32 bar song in 4/4", **When** its offline plan is made, **Then** it has 32 bars within one
   section's rounding and its length row reads "32 bars".
4. **Given** the planted fault (today's fixed 20 bars), **When** the same three briefs are planned, **Then** the check fails.

---

### User Story 2 - Without a length the plan is as today and says so (Priority: P1)

**Why this priority**: a person must be able to tell a length they chose from the program's own.

**Independent Test**: make the offline plan of a brief that states no length, before and after the change.

**Acceptance Scenarios**:

1. **Given** a new brief "a calm piano piece" with no length, **When** its offline plan is made, **Then** its sections are the default
   20 bars as today and every section row says "default".
2. **Given** a brief whose length field is set, **When** its plan is made, **Then** the field wins over any length in the text, as today.

---

### User Story 3 - Stored briefs replay unchanged (Priority: P1)

**Acceptance Scenarios**:

1. **Given** a stored brief without a "reading" field, or with "reading": 2, whose text says "90 seconds", **When** its plan draft is
   made, **Then** the draft is byte for byte the one of today (default 20 bars, no target length); the brief without a field gets the
   stored-brief note naming the length (a 2-marked brief gets no note, as today).
2. **Given** a new brief typed today whose text states a length, **When** it is saved, **Then** it carries "reading": 3.

### Edge Cases

- "8 bars of intro", "a 4 bar fill" or "16 bars each": a number of bars for a part of the song is not the song's length (the word
  rule of the Clarifications).
- A length of 0, outside 1 to 3600 seconds, or more than 2048 bars is not read as a length: the plan is the one without a length and
  its section rows say "default".
- Sections given for the song (the studio's sections option) win over a stated number of bars; no length row in bars is shown then.
- Two lengths in one text: the first one is used, as for the composer's own reading.
- The length field of the brief, when set, wins over the text.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: With the newest request reading, a length in seconds or minutes written only in the text MUST become the plan's target
  length.
- **FR-002**: With the newest request reading, a length in bars written only in the text MUST become the plan's length in bars, the
  default sections scaled to it in their proportions.
- **FR-003**: The plan made from such a brief MUST last the stated length within one section's rounding (at most one bar per section
  of the plan, counted in bars at the plan's tempo and metre).
- **FR-004**: The plan's report MUST name the length and that it came from the brief ("length 90 s ... kept", "length 32 bars ... kept").
- **FR-005**: Without a stated length the plan MUST be as today and its section rows MUST say "default".
- **FR-006**: Stored briefs (no reading or reading 2) MUST give today's plan draft, byte for byte; a brief without a reading field gets
  the stored-brief note naming the length in the text that its plan does not take. A new brief whose text states a length MUST be marked with the newest reading.
- **FR-007**: The length field, when set, MUST win over the text. Nothing is sent and no provider is contacted.

### Key Entities

- **Stated length**: seconds, minutes or bars read from the text (the first one), with the phrase as written.
- **Plan length row**: the report row "length" with the brief's value, the plan's value and kept or changed.

## Success Criteria *(mandatory)*

- **SC-001**: For 3 of 3 stated lengths (seconds, minutes, bars) the plan's length is within one section's rounding of the stated one;
  the planted fixed 20 bars fails all 3.
- **SC-002**: Each of those 3 plans names its length in its report.
- **SC-003**: A brief without a length gives the same plan as today, with every section row "default".
- **SC-004**: 0 stored briefs change their plan draft; the note names the unused length.
- **SC-005**: The check runs on the person's way (the studio's song command with a brief file), with the planted fault.

## Assumptions

- The minutes and seconds forms are the ones the composer already reads from a text ("3 minutes", "90 seconds", "2.5 min").
- The default draft (intro 4, verse 8, chorus 8) is scaled for a length in bars; for seconds the offline planner makes its own sections
  for the target, as it already does for the length field.
- Predecessor MG-3949 (key and length against an AI plan) is pending and not on this branch; this feature covers the offline plan only.
- The composer's own route (compose with a brief) already follows minutes and seconds in the text; a length in bars there is out of scope.
