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

- Q: Which "N bars" phrases state the song's length? → A: Only those where the text really says so (corrected on 2026-12-22 after a
  reader's finding: the first wording took the first "N bars" unless a listed word followed, so "a 12-bar blues, 3 minutes" planned 12
  bars and "change the chord every 4 bars" planned 4): "N bars long", "N bars in total", "N bars total", "N bars overall", "a N-bar
  song" or "a N bar track" (song, track, tune, piece, groove, jam, number, composition, arrangement), "length N bars", "lasting",
  "lasts", "runs" or "running N bars", "a song of N bars", "the song is N bars", "a groove for N bars", or bars as the whole of a phrase
  between punctuation or the ends of the text ("funk in E minor, 32 bars"; "a", "an", "about", "around", "roughly", "just", "only",
  "exactly", "of", "is" and "for" may stand before the number). N is 1 to 2048. Every other bar count is no length: a form name ("a
  12-bar blues"), "every 4 bars", "after 8 bars", "an 8-bar intro", "8 bars of drums".
- Q: What does the plan do in doubt? → A: It keeps the default length and says so: a brief without a length field and without a length
  in its text, whose text has bar counts, gets the line `note: "4 bars" is not read as the song's length, so the plan keeps the default
  length; write "32 bars long" or a time such as "3 minutes" to set it` (the phrases quoted, "are" for several), as a warning of
  `studio song create --brief` (with the stored brief's note, which that route now shows too) and as `length_note` of
  `midigenesis_ws compose`.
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
- A form name with a time ("a 12-bar blues, 3 minutes"): the time is the length (180 s); the form name says nothing about it.
- "change the chord every 4 bars", "drums enter after 8 bars", "a drum fill every 8 bars": no length; the plan keeps the default length
  and the note says so.
- Several bar counts, one of them a length ("a groove for 24 bars, drums enter after 8 bars"): the one that is a length (24).
- A length of 0, outside 1 to 3600 seconds, or more than 2048 bars is not read as a length: the plan is the one without a length and
  its section rows say "default".
- Sections given for the song (the studio's sections option) win over a stated number of bars; no length row in bars is shown then.
- Two lengths in one text: the first one is used, as for the composer's own reading.
- The length field of the brief, when set, wins over the text. Such a brief is still marked with the newest reading when its text
  states a length, so once the field is cleared the text's length is read, not ignored without a word (added on 2026-12-22 after a
  reader's finding).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: With the newest request reading, a length in seconds or minutes written only in the text MUST become the plan's target
  length.
- **FR-002**: With the newest request reading, a length in bars written only in the text, in one of the forms of the Clarifications,
  MUST become the plan's length in bars, the default sections scaled to it in their proportions. Any other bar count MUST NOT change the
  plan's length; a stated time MUST win over a form name.
- **FR-008**: When the plan keeps the default length although the text has bar counts (no length field, no length in the text), the
  person MUST be told in the note of the Clarifications, on `studio song create --brief` and on `midigenesis_ws compose`; the stored
  brief's note (FR-006) MUST also appear on `studio song create --brief`.
- **FR-003**: The plan made from such a brief MUST last the stated length within one section's rounding (at most one bar per section
  of the plan, counted in bars at the plan's tempo and metre).
- **FR-004**: The plan's report MUST name the length and that it came from the brief ("length 90 s ... kept", "length 32 bars ... kept").
- **FR-005**: Without a stated length the plan MUST be as today and its section rows MUST say "default".
- **FR-006**: Stored briefs (no reading or reading 2) MUST give today's plan draft, byte for byte; a brief without a reading field gets
  the stored-brief note naming the length in the text that its plan does not take. A new brief whose text states a length MUST be marked with the newest reading.
- **FR-007**: The length field, when set, MUST win over the text. Nothing is sent and no provider is contacted. A new or changed text
  that states a length MUST be marked with the newest reading whether or not the length field is set.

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
- **SC-006**: Of 20 typed texts (the reader's three of 22 December among them), each gives the length of its row (a time, a number of
  bars, or none); the planted reader that takes the first "N bars" fails rows, and the planted route that says nothing about the default
  length fails on the person's way.

## Assumptions

- The minutes and seconds forms are the ones the composer already reads from a text ("3 minutes", "90 seconds", "2.5 min").
- The default draft (intro 4, verse 8, chorus 8) is scaled for a length in bars; for seconds the offline planner makes its own sections
  for the target, as it already does for the length field.
- Predecessor MG-3949 (key and length against an AI plan) is pending and not on this branch; this feature covers the offline plan only.
- The composer's own route (compose with a brief) already follows minutes and seconds in the text; a length in bars there is out of scope.
