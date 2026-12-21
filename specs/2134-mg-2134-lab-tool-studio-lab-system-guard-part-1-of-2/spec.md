# Feature Specification: The frozen checks Q1-Q8 score a planted song file

**Feature Branch**: `feat/g-lab-3`

**Created**: 2026-12-21

**Status**: Draft

**Input**: MG-2134 (ledger AC-1): "Q1-Q8 are taken word for word from design v6.9 §6.1, edge rules included; nothing is added or
loosened. Each rule has a positive and a negative planted fixture, and Q3-Q8 get a second independent implementation as the
design requires. A song with no export, result file or required log scores 0. Q1's independence is stated as limited"

## Clarifications

### Session 2026-12-21

Autonomous run: each answer is the recommended default, and each only reads the frozen text. Research then
ruled on the readings of Q3, Q6 and Q8: `docs/lab/research-review-audit/agents-1210b/b105/part-1-v7.1-q3-q6-ruling.md`
at commit 0786b94713e4c8cfe43e1d1f94cb625c5af3becd. Where that ruling differs from the frozen text, the ruling wins. The answers
below that follow it say "ruling".

- Q: Where do the expected meta events of Q3 come from, as the frozen text gives no list? → A (ruling): Text,
  copyright, track name, marker, end of track, tempo, time signature and key signature are expected, and any type that the sealed
  song table lists. Any other type fails.
- Q: What do Q3 to Q8 show for a file that cannot be read? → A (ruling): 0 for all of them, and the
  report says "unreadable". Q1 and Q2 are judged on their own.
- Q: Does a later 4/4 event fail Q4? → A: Yes. The source of the edge rule says that any other time signature event fails.
- Q: What may the conductor track hold? → A (ruling): Only the expected meta events. A note or any other channel event there fails
  Q6. Names, text and markers are never scored and never used to find a role.
- Q: Which note does an end belong to when several are open? → A (ruling): The earliest. A start and end at one tick with none open
  is a note of no length, drums included. A later end with nothing open is reported and passes.
- Q: How independent are the two implementations? → A: No shared reader, pairing or judging code. They have one author, so a
  wrong reading of the text could stand in both; the protocol says so.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A song file gets its eight verdicts (Priority: P1)

A researcher has one finished song: its export, its driver receipts and its sealed song table. The checker answers Q1 to Q8 with
1 or 0 each, and gives the reason for every 0.

**Why this priority**: the endpoint of the frozen design rests on these eight verdicts.

**Independent Test**: planted songs whose verdicts were worked out by hand.

**Acceptance Scenarios**:

1. **Given** a planted song that keeps every rule, **When** it is scored, **Then** all eight verdicts are 1.
2. **Given** a planted song that breaks one rule of one row, **When** it is scored, **Then** that row is 0 with a reason, and the
   other rows have the values worked out by hand.
3. **Given** a plain song with a title, a key signature and sections, exported by the product, **When** it is scored, **Then** Q3
   and Q6 are 1 in both implementations.
4. **Given** a planted song at the allowed edge of a rule, **When** it is scored, **Then** that row is 1.
5. **Given** a song with no export, no receipt or no log, **When** it is scored, **Then** all eight verdicts are 0.

### User Story 2 - Two implementations agree (Priority: P1)

The design asks for a second implementation of Q3 to Q8, so that one coding mistake does not decide a verdict.

**Why this priority**: it is part of the frozen text.

**Independent Test**: every planted song is judged by both; the source of each is checked for the other's parts.

**Acceptance Scenarios**:

1. **Given** every planted song, **When** both implementations judge Q3 to Q8, **Then** they give the same verdicts and both
   equal the values worked out by hand.
2. **Given** a song on which they differ, **When** it is scored, **Then** the checker reports the difference and gives no score.

### User Story 3 - The rules stay the frozen rules (Priority: P2)

A maintainer can read the frozen text beside the checker, and a changed word is noticed.

**Why this priority**: the acceptance forbids any addition or loosening. Only research's ruling, cited beside the text, may read
it differently.

**Independent Test**: change one character of the copied text.

**Acceptance Scenarios**:

1. **Given** the copied text, **When** the test runs, **Then** its recorded hash matches.
2. **Given** one changed character, **When** the test runs, **Then** it fails.

### Edge Cases

- A file that cannot be read as a MIDI file fails Q3. Q4 to Q8 need a readable file, so they are 0 too, and the report says
  "unreadable". Q1 and Q2 keep their own verdicts.
- A readable file that breaks a rule of Q3 is still judged for Q4 to Q8.
- When a note ends and the next of the same pitch starts at one tick, they are read as two abutting notes, in either order in the
  file. A start and end at one tick with no earlier note open is a note of no length and fails Q8, drums included.
- When several notes of one pitch are open, an end belongs to the earliest.
- An end without a start is reported and passes. A start without an end fails.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The rows Q1 to Q8, the 8-bar onset rule and the rule for missing files MUST stand in the repository word for word,
  with the commit and path they come from. A test MUST fail when a character of them changes.
- **FR-002**: The checker MUST judge Q1 to Q8 by those rules, edge rules included, as research's ruling reads them, and MUST give a reason for every 0.
- **FR-003**: Each of Q1 to Q8 MUST have at least one planted song that passes at an edge of the row and one that fails, and each
  rule sentence of a row MUST have a planted song.
- **FR-004**: Q3 to Q8 MUST have two implementations. The second MUST have its own file reader and its own note pairing, and the
  two MUST share no judging code.
- **FR-005**: When the two differ, the checker MUST say so and MUST NOT give a score.
- **FR-006**: A song with no export, no receipt or no log MUST score 0 on every row. A second export fails Q2 only.
- **FR-007**: The statement "Q1 rests on driver receipts and hashes: independence limited" MUST be part of every answer.
- **FR-008**: Where the frozen text leaves a value to the sealed song table (tempo, role map, pitch ranges, drum notes, sections,
  requirement table, further expected meta events), the checker MUST read it from there and MUST refuse a table without it. It MUST NOT
  assume a default.
- **FR-009**: The checker MUST use no product code. It contacts nobody and opens only the folder it is given.

### Key Entities

- **Song folder**: export folder, log, receipt, song table.
- **Verdict**: row, 1 or 0, reasons, reports that do not change the verdict.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the planted songs get the verdicts worked out by hand, from both implementations.
- **SC-002**: Every row has at least 1 passing edge case and at least 1 failing case; the test counts them.
- **SC-003**: Differences between the copied rules and the frozen text: 0 characters.
- **SC-004**: With one rule removed from one implementation, the test fails.

- **SC-005**: A plain song exported by the product gets 1 for Q3 and Q6 from both implementations.

## Assumptions

- "Result file" is the driver's receipt, which holds the recorded hashes. The frozen text names the facts of the log but no
  file layout; the layout used here is described in the contract and adds no rule.
- The checker scores songs of the frozen 32-bar form only. Q9 to Q11 are other items.
- No study uses this checker yet. Before a run of record, research runs eight hand-judged cases that the author has not seen
  on the built checker; all must give the expected result.

## Dependencies

None. Offline; planted songs only.
