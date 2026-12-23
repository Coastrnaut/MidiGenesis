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

- Q: Which lengths in the text are the song's length? → A: What a length belongs to decides, not its form of words, and a length
  counts for the song only with a positive sign (the lead's rules of 23 December, after two readers' findings: the first rule took
  the first "N bars", the second missed "a 32-bar funk song" and took "a song using a 4-bar bassline" and "a second guitar").
  Every length and time is read first: N bars or measures (1 to 2048), N seconds or minutes (1 second to 60 minutes), also "2
  minutes 30 seconds", "1 minute 30 seconds", "3 min 30 sec", "two and a half minutes", "a 3-minute", "a hundred and twenty",
  number words; never an article or an ordinal ("a second guitar", "a minute change"). Each is then given an owner from the words
  of its clause (a clause ends at punctuation, at a ":" after a length, and at "then", "and", "with", "but", "plus", "followed";
  "drum and bass" stays one word):
  1. A "N-bar", "N bar", "N-minute", "a N min" describes the noun after it, adjectives and styles between (up to four words,
     ending at for, of, in, with, using, built, ...): a song word (song, track, tune, piece, music, ballad, jingle, ...) gives
     the song ("a 32-bar funk song", "a 3 minute solo piano piece"), and so do a loop, groove or beat at the start of the request
     ("a 16-bar house loop", "a 3 minute lofi beat") and a style alone ("a 2-minute waltz"); a part or an instrument gives a part
     ("a 30 second intro", "a song using a 4-bar bassline"); a form or pattern gives a repeat ("a 12-bar blues"); anything else
     is unclear.
  2. Next to the length, fillers skipped: a repeat word (every, after, over, the first, the last, ...) gives a repeat; a request
     about the whole (make, give, want, write, compose, keep, length, total, ...) or a song word gives the song ("make it 32 bars",
     "the song is 40 bars"); "lasting" or "runs" give the length to their subject ("a song lasting 3 minutes" the song, "an intro
     lasting 8 bars" the intro), or to the song when the phrase has none ("running 52 bars"); a part or an instrument gives a part
     ("give the drums 4 bars alone").
  3. Just after: "overall", "in total", "of" and a song word give the song; "of" and a part a part ("8 bars of drums"); each,
     before, after, into give a repeat ("the song modulates 8 bars before the end").
  4. A part, an instrument or a pattern named in the clause gives a part or repeat ("the intro is 8 bars long", "a funk track
     where the bass plays alone for 4 bars").
  5. A length that stands alone in its phrase, beside only fillers, styles, a key or a tempo ("funk in E minor, 32 bars", "3
     minutes at 120 bpm", "32 bars long"), is the song's, unless the phrase before is only a part's name ("the bridge, 8 bars");
     a list of parts before it does not take it away ("a pop song with intro, verse and chorus, 3 minutes").
  6. Anything else is unclear.
  Exactly one length for the whole song counts (the same length twice counts once). With none, or with several that differ, the
  plan keeps the default length and the note names what was seen. A song under 10 seconds is always said.
- Q: What does the plan do in doubt? → A: It keeps the default length and says so: a brief without a length field and without one
  length for the whole song, whose text has lengths, gets the line `note: the plan keeps the default length, as the text gives no
  length for the whole song: "8 bars" (a part of the song), "4 bars" (a repeat or a form); write one length for the whole song, such
  as "32 bars long" or "3 minutes", to set it` ("several lengths for the whole song that differ" when there are several; the owners
  "the whole song", "a part of the song", "a repeat or a form", "unclear", "outside 1 to 2048 bars or 1 second to 60 minutes"). A
  song length under 10 seconds gets `note: the plan follows "5 seconds", a song of only 5 second(s); write a longer length, such as
  "3 minutes", if that is not meant`. The note is a warning of `studio song create --brief` (with the stored brief's note, which
  that route now shows too), `length_note` of `midigenesis_ws compose`, and a "Note:" line under the brief in the studio window
  (with a stored brief's reading note).
- Q: Does `midigenesis_ws compose --brief` follow the same length? → A: Yes (the lead's rule 4, one reader for all ways, so a note
  never contradicts what is made): with the newest reading, compose takes the length of these rules, a time as it is and bars at
  the plan's tempo and metre, and the default when the text gives none; the prompt compiler's own time is not used there.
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

- "8 bars of intro", "a 4 bar fill" or "16 bars each": a number of bars for a part of the song is not the song's length (rules 1 to
  4 of the Clarifications).
- A form name with a time ("a 12-bar blues, 3 minutes"): the time is the length (180 s); the form name says nothing about it.
- "change the chord every 4 bars", "drums enter after 8 bars", "a groove for 24 bars", "built on a 2-bar groove": no length; the
  plan keeps the default length and the note says so.
- Parts with their lengths ("Intro: 8 bars, verse: 16 bars, chorus: 16 bars", "intro (8 bars), verse (16 bars)"): no length; the
  note names each as a part. With a total as well ("verse 8 bars, chorus 8 bars, 40 bars in total"): the total.
- A song with a part ("a 48-bar trance track with a 16-bar breakdown", "an 8 bar intro and a 3 minute song"): the song's length.
- Times: "a 3-minute song" 180 s, "a 90-second jingle" 90 s, "2 minutes 30 seconds" 150 s, "two and a half minutes" 150 s; "a 30
  second intro" is a part; "90 beats a minute" is a tempo, not a time.
- A length of 0, outside 1 to 3600 seconds, or more than 2048 bars is not read as a length: the plan is the one without a length,
  its section rows say "default", and the note names it as outside the range.
- Sections given for the song (the studio's sections option) win over a stated number of bars; no length row in bars is shown then.
- Two different lengths for the whole song ("32 bars, about 2 minutes"): neither; the default, and the note names both.
- An article or an ordinal is no number: "I want a second guitar on top", "a minute change in the bridge" have no length.
- A length beside an instrument or a part ("a song using a 4-bar bassline", "keep the bass out for 8 bars", "the melody runs 8
  bars") is a part's; with no positive sign ("a song in 8 bar blocks") it is unclear: the default and the note.
- "5 seconds": the plan follows it, and the note says that the song is under 10 seconds.
- The length field of the brief, when set, wins over the text. Such a brief is still marked with the newest reading when its text
  states a length, so once the field is cleared the text's length is read, not ignored without a word (added on 2026-12-22 after a
  reader's finding).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: With the newest request reading, the one length for the whole song written only in the text (Clarifications), when it
  is a time, MUST become the plan's target length.
- **FR-002**: With the newest request reading, the one length for the whole song written only in the text, when it is a number of
  bars, MUST become the plan's length in bars, the default sections scaled to it in their proportions. A length that belongs to a
  part, a repeat or a form, an unclear one, or several lengths for the whole song that differ MUST NOT change the plan's length. A
  wrong length without a word is the fault to avoid: in doubt the default stays and FR-008's note is given.
- **FR-008**: When the plan keeps the default length although the text has lengths (no length field, no single length for the whole
  song), or follows a length under 10 seconds, the person MUST be told in the note of the Clarifications, naming each length with
  what it belongs to, on `studio song create --brief`, on `midigenesis_ws compose` and in the studio window's brief; the stored
  brief's note (FR-006) MUST also appear on `studio song create --brief` and in the studio window.
- **FR-009**: With the newest reading, `midigenesis_ws compose --brief` MUST make the length the plan takes (Clarifications), so
  that no note contradicts what is made.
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
- **SC-006**: Of the 156 rows of the length table (every text of the readings of 22 and 23 December, the earlier tables and the
  made-up ones, 43 of them new on 23 December, and five with the unit right after the digits, "3min techno"), each gives the length of its row (a time, a number of bars, or none); against
  today's main no row is worse and no wrong length comes without a note; the planted reader that takes the first "N bars" fails
  rows, the planted route that says nothing about the default length fails on the person's way, and the planted compose route
  that follows the prompt compiler's time fails the compose rows.

## Assumptions

- Known limits, for a later entry (the lead, 23 December; the third reader's list): a request word beside a part's length is
  taken for the song without a note ("I want 4 bars of piano first", "I need 2 bars of noise", "give it 16 bars of tension",
  "make 8 bars darker", "a trance track, 16 bars ambient, then full energy", "a waltz, 8 bars slow", "a jazz piece, 12 bars
  swing, 12 bars latin"); the default with the note where main's compose took the time ("2 minutes of solo piano", "a 90 second
  theme for a game", "a 90 second drum solo"); "2 minutes, 30 seconds" is read as two lengths, "a one minute intro song for my
  podcast" as a part, and "a song of 2:30" is not seen (as on main). MG-4134: a correction in spoken numbers ("one twenty bpm,
  no, one twenty-six") is dropped without the line.

- The minutes and seconds forms are the ones the composer already reads from a text ("3 minutes", "90 seconds", "2.5 min").
- The default draft (intro 4, verse 8, chorus 8) is scaled for a length in bars; for seconds the offline planner makes its own sections
  for the target, as it already does for the length field.
- Predecessor MG-3949 (key and length against an AI plan) is pending and not on this branch; this feature covers the offline plan only.
- The composer's own route (compose with a brief) already follows minutes and seconds in the text; a length in bars there is out of scope.
