# Feature Specification: A metre written in words is read, or the person is told (MG-4310, with MG-5030)

**Feature Branch**: set by the lead
**Created**: 2026-12-23
**Status**: Draft
**Input**: MG-4310: "a waltz" or "three-four" gets no metre from one of the two readers of a request, without a word.

## What happens today

Read in the version of before (420db9ac30), not run; the places in the source files are in plan.md, "Results":

- The brief editor, which reads a request without AI, reads only "a/b" as one word. "A funk waltz" gives the
  profile's 4/4, marked as the profile's own value. It also takes "1/16" of "1/16 hats" as a metre, which the other reader doesn't.
- The reader for `generate`, `compose` and the studio's song brief knows fractions and
  "waltz" (3/4). It doesn't know "three-four" or "in six eight" and says nothing about them.
- A fraction that can't be used is already named on this second route ("metre 0/4 in the text is not used").
- Run by research on 2026-12-26 (R302, R309): "three-quarter time" gives 4/4 without a word in `generate`, `compose` and `studio song
  create`; "not a waltz" gives 3/4; "techno with a 1/16 synth line" gives metre 1/16 and 8 seconds of music; "1/8 delay on the lead, in
  3/4" loses its 3/4; "a waltz" is 3/4 in `generate` and `compose` and 4/4 in `studio song create`.
- The offline Write of the brief editor asks only whether the profile accepts the brief: a metre field that can't be read is dropped
  and the song is composed in the old metre. The paid Write refuses the same brief.
- Every stored request keeps the number of the reading it was made with (MG-3948), so an old song replays unchanged. New words
  therefore need a new reading number.

## Clarifications

### Session 2026-12-23

No person was asked; each answer is the careful default, chosen by the writer of this specification.

- Q: Does an unresolved metre in the brief editor stop the writing of the song? → A: Yes, as every unresolved value does today. The
  person sets the metre once; a song in a guessed metre costs more.
- Q: Is "in seven" read as 7/8 or 7/4? → A: Neither. It is named. Only a pair of words or a fixed name gives a metre.
- Q: May the new words count for requests that are already stored with reading 3? → A: No. They need reading 4, so that a stored song
  replays unchanged.

### Session 2026-12-26

No person was asked. The answers are research's sentences (XBB) and the lead's rulings; the last three are the writer's careful defaults.

- Q: Does a note value ever set or hide the metre? → A: No. A fraction with the upper number 1 is a metre only when "time", "metre", "meter"
  or "signature" follows it directly and "feel" does not follow that ("1/2 time feel" is none). A metre stated elsewhere always counts.
- Q: Do "6/8 feel" and "12/8 feel" stay metres? → A: Yes. Only the upper number 1 is concerned.
- Q: Is "not a waltz" a wish that must be settled in the brief editor? → A: No. It gives no metre, asks for no waltz style and is named in
  one line; the editor shows the profile's metre, and nothing stands open.
- Q: Is a brief file without a reading number read anew, so that its waltz becomes 3/4 in `studio song create`? → A: No. Old requests are
  never read again. The warning now names the waltz and its metre, and says which number reads the file as a new request.
- Q: How does a person accept the metre that is shown while the row stands open? → A: By typing it, also when the value is the same.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The words give the metre, on both routes (Priority: P1)

A person writes "a slow funk waltz" or "in six eight" and gets 3/4 or 6/8, in the brief editor as well as with `generate` and
`compose`.

**Why this priority**: a song in the wrong metre is wrong from the first bar.

**Independent Test**: the table of [contracts/words.md](contracts/words.md), read by `generate`, `compose`, `studio song create` and the
brief editor, with the same expected metre.

**Acceptance Scenarios**:

1. **Given** "a waltz", "three-four", "three four time" or "in six eight", **When** either route reads it, **Then** the metre is 3/4,
   3/4, 3/4 and 6/8.
2. **Given** a sentence with a fraction and words ("a waltz in 6/8"), **When** either route reads it, **Then** the fraction wins, as
   today.
3. **Given** "1/16 hats", **When** the brief editor reads it, **Then** it is no metre, as on the other route.
4. **Given** "three four-bar phrases", "two-four bars" or "four eight-bar sections", **When** it is read, **Then** it gives no metre.
5. **Given** "techno with a 1/16 synth line", "1/8 delay", "1/4 kick" or "1/2 time feel", **When** any route reads it, **Then** it gives no
   metre and no line.
6. **Given** "1/8 delay on the lead, in 3/4" or "techno in 3/4 with a 1/8 delay on the lead", **When** any route reads it, **Then** the metre
   is 3/4.

---

### User Story 2 - Words that aren't understood are named (Priority: P2)

A person writes "funk in seven". The program doesn't guess; it says which words it didn't read and how to write them.

**Why this priority**: a guess in 4/4 without a word is found only after listening, but it is rarer than a metre that can be read.

**Independent Test**: 9 sentences that must give one line and 12 that must give none, on every route.

**Acceptance Scenarios**:

1. **Given** "in seven", "compound time" or "an odd metre" and no other metre, **When** `generate` or `compose` reads it, **Then** a line
   quotes the words, says that they are not read as a metre and gives the form that is ("7/8").
2. **Given** the same words, **When** the brief editor reads them, **Then** the metre row stands among the unresolved values with the
   same sentence, until the person sets the metre.
3. **Given** a brief with an open metre row, or a metre field that can't be read, **When** the person presses Write, **Then** the offline
   Write refuses as the paid Write does, with the field and the reason, and makes no song.
4. **Given** "not a waltz", **When** it is read, **Then** there is no metre from it, no waltz style and one line.
5. **Given** a metre that was read, **When** the text also says "steady metre", **Then** no such line appears.

---

### User Story 3 - Stored requests stay as they are (Priority: P1)

A person opens or replays a song from last week and gets the same music, although the program reads more words now.

**Why this priority**: a changed old song would be lost work.

**Independent Test**: 5 sentences with metre words under each earlier reading.

**Acceptance Scenarios**:

1. **Given** a stored request or brief with reading 1, 2 or 3 and the word "three-four", **When** it is replayed, **Then** the plan and
   the file equal the earlier ones.
2. **Given** a brief file without a reading number that says "a waltz", **When** `studio song create` plans it, **Then** the plan is the
   earlier one and a warning says that it keeps the default metre, not the waltz's 3/4.

### Edge Cases

- Capital letters and "metre"/"meter" are equal.
- Two different metres in words: the first counts, as with fractions.
- "Common time" is 4/4 and "cut time" is 2/2.
- "Three-four with strings" has nothing that marks it as a metre: it is named, not guessed.
- "No drums in waltz time" refuses the drums, not the waltz.
- "In three" alone may mean 3/4 or 3/8: it is named, not guessed.
- "In two parts" and "in four sections" say nothing about the metre and give no line.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Both routes MUST read the metre with one rule and one table of words.
- **FR-002**: The table MUST hold: waltz (3/4), common time (4/4), cut time (2/2), and an upper number word from two to sixteen with a
  lower word two, four, eight or sixteen, joined by a hyphen, or by a space when "in" stands before or "time", "metre" or "meter" after. It MUST also
  hold an upper number word with "quarter", "eighth" or "sixteenth" (or the plural) before "time", "metre" or "meter" ("three-quarter time"
  is 3/4), and two, three or four (word or digit) with "beats to the bar", "beats per bar" or "beats in a bar" (2/4, 3/4, 4/4).
- **FR-003**: A pair counts when "in", "a" or "an" stands directly before it, or "time", "metre", "meter", "feel", "groove" or the end of a
  clause directly after it. Any other pair is not read as a metre and gives the line of FR-005, except before a counted word (bar, beat,
  measure, part, section, phrase, times, minute, second, hour, note, chord, voice, track, layer, verse, chorus or an instrument word),
  where it gives nothing. A pair joined by a space counts only by FR-002: "a" or "an" before it is not enough, because it may be two
  counts, and it gives no line. A counted word after the pair always wins ("in four eight-bar sections", "a three-four minute song"), and
  so does a word joined to the pair by a hyphen ("in two four-piece groups"). One exception: "a three-four beat" is named, as a rhythm may
  be meant.
- **FR-004**: A fraction in digits MUST win over words. A pair of words MUST win over "waltz". "Not a waltz" and "no waltz" MUST give no
  metre and ask for no waltz style; they give one line when no metre was read ("not a waltz, in 4/4" needs none).
- **FR-005**: When no metre was read and the text holds "time signature", "metre", "meter", "compound time", "triple time", "odd time", more
  than four "beats to the bar", or "in" with a number word as below, the person MUST get one line that quotes the words and shows the form that is read.
  "In" with a number word from five to sixteen counts here, whatever follows ("in seven", "in seven swing", "in five like Take Five"),
  except a counted word of FR-003, another number, "to", "or", "different", "more", or octave, key, step, movement, day, week, year,
  language. From two to four it counts only at the end of a clause or before "time", "metre", "meter", "with", "at", "for", "on", "by",
  "but", "over", "and", "feel", "groove", "please" or "throughout", because "in two languages" is common. "And a half" never counts.
- **FR-006**: In the brief editor this line MUST be an unresolved row of the metre; the form of the stored brief MUST NOT change.
  The offline Write MUST refuse a brief that has any open row, by the same rule and in the same words as the paid Write (field and
  reason), and no song is made. Typing a metre closes the row, also when it is the value shown.
- **FR-007**: The new words MUST belong to a new reading number (4). Readings 1 to 3 MUST read every text as today. A new
  request MUST store 4 only when 4 reads its text differently from 3, so that all other new requests are stored as today.
  Two places always follow the newest reading: the text typed for an adherence check, and the highest number that the MCP tool accepts.
  A stored brief whose metre the plan leaves out MUST be named in the reading note.
- **FR-008**: The fixed texts sent to an AI MUST NOT change; only the value of the metre in them follows the brief, as today.
- **FR-009** (MG-5030): In reading 4 a fraction with the upper number 1 MUST be a metre only when "time", "metre", "meter" or "signature"
  follows it directly and "feel" does not follow that word. It MUST never hide a metre that stands elsewhere in the text.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the 41 sentences of contracts/words.md the four readers (generate, compose, studio song create, brief editor) give the
  expected metre in 41 of 41; seven of them also through the three real commands, with the metre read from the written file or plan.
  Planted fault that must turn exactly this test red: the brief editor drops the metre that the reader found (and keeps its line).
- **SC-002**: 9 of 9 sentences with words that aren't understood give exactly one line, and 12 of 12 sentences without such words give none.
  Planted fault: the line left out.
- **SC-003**: 5 of 5 sentences with metre words give the same plan as before under readings 2 and 3 and without a number. Planted fault: the words read under
  reading 3.
- **SC-004**: "Funk in seven" and a metre field that says "waltz" are refused by the offline Write with the field and the reason, 0 songs
  made; after 7/8 (or the shown 4/4) is typed the song is made in that metre. Planted fault: only the profile check is asked.
- **SC-005** (MG-5030): 5 of 5 note values of contracts/words.md set no metre, and 3 of 3 sentences keep the metre stated beside one. Planted fault: the upper number 1 counts again.

## Assumptions

- MG-4299 makes the preview equal to the file; it reads the metre through the same reader and needs nothing from here.
- MG-4022 also changes how the brief editor reads a request without AI; the order doesn't matter.
- Other languages are out of scope.
