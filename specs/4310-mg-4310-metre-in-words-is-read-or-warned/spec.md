# Feature Specification: A metre written in words is read, or the person is told (MG-4310)

**Feature Branch**: set by the lead
**Created**: 2026-12-23
**Status**: Draft
**Input**: MG-4310: "a waltz" or "three-four" gets no metre from one of the two readers of a request, without a word.

## What happens today

Read in this version (420db9ac30), not run:

- The local brief of the brief editor (src/ai/brief.cpp:451-458, `localBrief`) reads only "a/b" as one word. "A funk waltz" gives the
  profile's 4/4, marked as the profile's own value. It also takes "1/16" of "1/16 hats" as a metre, which the other reader doesn't.
- The reader for `generate`, `compose` and the studio's song brief (src/ai/ai.cpp:944-986, `statedMeterInPrompt`) knows fractions and
  "waltz" (3/4). It doesn't know "three-four" or "in six eight" and says nothing about them.
- A fraction that can't be used is already named on this second route ("metre 0/4 in the text is not used").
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

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The words give the metre, on both routes (Priority: P1)

A person writes "a slow funk waltz" or "in six eight" and gets 3/4 or 6/8, in the brief editor as well as with `generate` and
`compose`.

**Why this priority**: a song in the wrong metre is wrong from the first bar.

**Independent Test**: a table of sentences, read by both routes, with the same expected metre.

**Acceptance Scenarios**:

1. **Given** "a waltz", "three-four", "three four time" or "in six eight", **When** either route reads it, **Then** the metre is 3/4,
   3/4, 3/4 and 6/8.
2. **Given** a sentence with a fraction and words ("a waltz in 6/8"), **When** either route reads it, **Then** the fraction wins, as
   today.
3. **Given** "1/16 hats", **When** the brief editor reads it, **Then** it is no metre, as on the other route.
4. **Given** "three four-bar phrases", "two-four bars" or "four eight-bar sections", **When** it is read, **Then** it gives no metre.

---

### User Story 2 - Words that aren't understood are named (Priority: P2)

**Acceptance Scenarios**:

1. **Given** "in seven", "compound time" or "an odd metre" and no other metre, **When** `generate` or `compose` reads it, **Then** a line
   quotes the words, says that they are not read as a metre and gives the form that is ("7/8").
2. **Given** the same words, **When** the brief editor reads them, **Then** the metre row stands among the unresolved values with the
   same sentence, until the person sets the metre.
3. **Given** a metre that was read, **When** the text also says "steady metre", **Then** no such line appears.

---

### User Story 3 - Stored requests stay as they are (Priority: P1)

**Acceptance Scenarios**:

1. **Given** a stored request or brief with reading 1, 2 or 3 and the word "three-four", **When** it is replayed, **Then** the plan and
   the file equal the earlier ones.

### Edge Cases

- Capital letters and "metre"/"meter" are equal.
- Two different metres in words: the first counts, as with fractions.
- "Common time" is 4/4 and "cut time" is 2/2.
- "In three" alone may mean 3/4 or 3/8: it is named, not guessed.
- "In two parts" and "in four sections" say nothing about the metre and give no line.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Both routes MUST read the metre with one rule and one table of words.
- **FR-002**: The table MUST hold: waltz (3/4), common time (4/4), cut time (2/2), and an upper number word from two to sixteen with a
  lower word two, four, eight or sixteen, joined by a hyphen, or by a space when "in" stands before or "time", "metre" or "meter" after.
- **FR-003**: Such a pair MUST NOT count when a hyphen and a letter or a counted word (bar, beat, measure, part, section, phrase, times,
  minute, second, or a note word) follows it.
- **FR-004**: A fraction in digits MUST win over words. A pair of words MUST win over "waltz".
- **FR-005**: When no metre was read and the text holds "time signature", "metre", "meter", "compound time", "triple time", "odd time" or "in"
  with a number word at the end of a clause, the person MUST get one line that quotes the words and shows the form that is read.
- **FR-006**: In the brief editor this line MUST be an unresolved row of the metre; the form of the stored brief MUST NOT change.
- **FR-007**: The new words MUST belong to a new reading number (4). Readings 1 to 3 MUST read every text as today. A new
  request MUST store 4 only when 4 reads its text differently from 3, so that all other new requests are stored as today.
- **FR-008**: The fixed texts sent to an AI MUST NOT change; only the value of the metre in them follows the brief, as today.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For a table of at least 20 sentences both routes give the expected metre and agree in 20 of 20, among them the ledger's three.
  Planted fault that must turn exactly this test red: the brief editor drops the metre that the reader found (and keeps its line).
- **SC-002**: 6 of 6 sentences with words that aren't understood give exactly one line, and 6 of 6 sentences without such words give none.
  Planted fault: the line left out.
- **SC-003**: Stored requests with readings 1 to 3 and metre words give the same plan as before. Planted fault: the words read under
  reading 3.

## Assumptions

- MG-4299 makes the preview equal to the file; it reads the metre through the same reader and needs nothing from here.
- MG-4022 also works in `localBrief`; the order doesn't matter.
- Other languages are out of scope.
