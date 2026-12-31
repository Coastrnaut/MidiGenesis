# Feature Specification: Lost lines at a join are noticed

**Feature Branch**: `feat/mg-4251-lost-lines`

**Created**: 2026-12-22

**Status**: Draft

**Input**: Ledger MG-4251 (predecessor MG-4199). Research cut songs that had joined correctly. With one line lost, 25 of 40 were accepted with a wrong
MIDI file; with one line repeated, none. In 158 real joined songs no such loss was found. Five checks, written as a script, caught 56% of the
wrong songs (55% on songs that were not used to choose them), for one needless hold in 158 real songs. The set was adjusted after the first results and then tested on fresh songs.
Source: docs/lab/research-review-audit/seam-damage-test.md on the branch research/paper.

## Clarifications

### Session 2026-12-22

Answered by the working agent without a person, each with the careful and reversible choice.

- Q: AC-1 says that a song with a sign is held, AC-5 says that research repeats its test first. What happens until then? → A: Signs are always named, and hold a
  song only when the plan says so. Without the setting nothing is held (FR-009, FR-015).
- Q: May a plan ask for the setting when continued answers aren't allowed in it? → A: No, such a plan is refused with the reason, since no join could
  ever be checked (FR-016).
- Q: In which dialect are the parts read when the run is mixed or names none? → A: In the first dialect, funk before industrial, that reads the whole
  joined text without an error. If none does, the song isn't checked and the record says so (FR-017).
- Q: Does a sign stop the import or the building of a song that was taken? → A: No, it is a warning (FR-008).
- Q: Do the signs go away when a person accepts a held song? → A: No. They stay in the record and in the warnings; the person's name is added (FR-011).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The record of a joined song names the signs of a loss (Priority: P1)

A person runs a lane. A song comes in two pieces, and the join is taken. Today nothing says that a line may be missing at the cut. With this feature
the record and the warnings of the song name each sign of a loss that the text shows, with the place.

**Why this priority**: it costs nothing, holds no song, and research can measure the checks on real runs with it.

**Independent Test**: join a made-up song for each of the five signs and one without any sign, and read the records.

**Acceptance Scenarios**:

1. **Given** a joined song whose part at the cut has 3 bars and is placed on 4 bars only, **When** its record is read, **Then** it names the check
   `part_length`, the part and the line.
2. **Given** a joined song in which a part away from the cut is written and never placed, **When** its record is read, **Then** it names `unplaced_part`.
3. **Given** a joined song in which two drum rows of the same bars in the part at the cut differ in length, **When** its record is read, **Then** it
   names `drum_rows`.
4. **Given** a joined song in which a `BAR` line of the part at the cut has nothing under it, **When** its record is read, **Then** it names
   `empty_bar`.
5. **Given** a joined song in which a note line or a drum row stands twice in the part at the cut, **When** its record is read, **Then** it names
   `line_twice`.
6. **Given** a joined song without any of these, **When** its record is read, **Then** it says that the five checks found nothing, and not that the song
   is complete.

---

### User Story 2 - A person decides that signs hold a song (Priority: P1)

A person who would rather look at a song than file a wrong one writes into the plan of the lane which checks hold a song.

**Why this priority**: this is what the ledger asks for (AC-1, AC-2); it stays a choice until research has repeated its test (AC-5).

**Independent Test**: run the made-up songs of User Story 1 with the setting, and again with one check left out.

**Acceptance Scenarios**:

1. **Given** a plan in which all five checks hold, **When** a song with one sign is joined, **Then** it is held; both answers, the stream and the
   joined text are kept; the note names the check and the place.
2. **Given** a plan in which four of the five checks hold, **When** a song with only the fifth sign is joined, **Then** it is taken and the record names
   the sign.
3. **Given** a song that a check holds, **When** the person looks at the join and accepts it, **Then** the text that they saw is filed with their name.
4. **Given** a plan without the setting, **When** a song with signs is joined, **Then** it is taken as today.

---

### User Story 3 - Nobody takes "no sign" for "complete" (Priority: P2)

A person reads the guide or a record and learns what the checks can't see.

**Why this priority**: the checks find about half of the losses. A wrong promise would be worse than no check.

**Independent Test**: read the guide and the words of a song without signs.

**Acceptance Scenarios**:

1. **Given** the command guide, **When** a person reads about joined songs, **Then** it says that some losses can't be seen from the text alone, and
   names examples.
2. **Given** any text of the program about a joined song, **When** a person reads it, **Then** it never says that the song is complete.

### Edge Cases

- A song that came in one piece, or whose last answer is the whole song: not checked, and its record has no such entry.
- The part at the cut: the parts in which the last character before the cut and the first after it stand. A cut inside a line has one part; a cut
  at the end of a part has two or one.
- The cut lies in the header or in a section: no part is at the cut. Only `unplaced_part` can find something.
- A part with a `BARS` line, with its own metre or unit, or copied from another part: its length is not judged, because the text promises or
  changes it.
- A part that other parts are copied from: its length is not judged against its places.
- A place with `once`, `loop`, `from=` or `skip=` says nothing about the length and is left out.
- A part of an uneven length that fits one of its places (9 bars on 9 bars) is no sign. Both conditions must hold.
- The part at the cut is never placed: no sign, since writers sometimes begin a part again under a new name after a cut (4 of 5 real cases).
- The same empty `BAR` line twice at the cut: no sign; the bar rule already judges it (MG-4250).
- Two equal `M`, `G`, `S` or `A` lines: no sign, two equal bars are normal.
- A drum row whose length can't be read from its characters (a repeat in brackets): not compared.
- A drum row that stops in the middle of a bar is an error at a join, as today, whatever this feature says.
- The song can't be read as a chart: it is held as today, and the checks aren't asked.
- Several cuts: every cut is looked at.
- A check that finds the same thing several times names the first place and the number.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The program MUST look for five signs in every song that it joined from several answers: `part_length`, `unplaced_part`, `drum_rows`,
  `empty_bar` and `line_twice`.
- **FR-002**: `part_length`: the part at the cut is not 1, 2, 4, 8, 12, 16, 24 or 32 bars long, and no place of the part is a whole multiple of its
  length, and it has at least one place.
- **FR-003**: `unplaced_part`: a part that isn't at the cut is written, is placed nowhere, and no other part is copied from it.
- **FR-004**: `drum_rows`: two drum rows of the part at the cut that belong to the same bars have different numbers of steps.
- **FR-005**: `empty_bar`: a `BAR` line of the part at the cut has nothing but blank lines and comments under it, and the next line isn't the same
  `BAR` line.
- **FR-006**: `line_twice`: in the part at the cut two equal `N` lines follow each other, or the same drum has two rows in the same bars; or the two
  lines at the cut are equal. `M`, `G`, `S`, `A` and `BAR` lines are left out.
- **FR-007**: The record of a joined song MUST name every sign with its check, the line and a sentence for a person, and the version of the
  checks. A joined song without signs MUST have an empty list.
- **FR-008**: Each sign MUST also be a warning when the song is imported, built or shown.
- **FR-009**: By default no sign MUST hold a song. A plan MAY name the checks that hold, any of the five and each alone. The setting is part of what a
  person approves: plan and consent show it.
- **FR-010**: A song that a check holds MUST keep every answer and the joined text, name the check and the place, and MUST NOT be sent again by itself.
- **FR-011**: A person MUST be able to accept such a song with the same command as any other held join; the text that is filed is the text that was
  shown. The signs stay in the record and in the warnings beside the person's name.
- **FR-012**: Songs in one piece and songs whose last answer stands alone MUST NOT be checked.
- **FR-013**: The guide MUST say that some losses can't be seen from the text alone, with examples. No text of the program may say or suggest that
  a joined song without a sign is complete.
- **FR-014**: The checks MUST NOT change the joined text, the choice between the two readings of a cut, or the request text. Stored records stay as they
  are.
- **FR-015**: The checks MUST NOT hold songs by default before research has repeated its test with the finished build and the lead has decided it.
- **FR-016**: A plan with the setting MUST be refused when it doesn't allow continued answers, names an unknown check, names a check twice or in another
  order than FR-001, or has an empty list, so that one meaning has one written form.
- **FR-017**: The parts MUST be read in the dialect of the run; for a mixed run or none, in the first of funk and industrial that reads the whole text
  without an error. When none does, no sign is looked for and the record says "not checked".

### Key Entities

- **Sign**: the name of a check, a line of the joined text, a sentence, and whether it held the song.
- **Setting of the plan**: the list of checks that hold a song. Not there: none.
- **Version of the checks**: a number in the record of a joined song. This feature is version 1.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For each of the five checks at least one made-up song shows its sign alone, and at least one near miss doesn't show it.
- **SC-002**: With one check switched off in the program (planted, each of the five), the tests of exactly that check fail.
- **SC-003**: With all five holding, 5 of 5 made-up songs are held; with one left out of the setting, its song is taken: 5 of 5.
- **SC-004**: 100% of the joins that today's tests take are still taken without the setting, with the same text.
- **SC-005**: A held song is accepted by a person in one step, and the filed text is byte for byte the text that was shown.
- **SC-006**: Research repeats its test with the finished build and reports the share of wrong songs with a sign and the needless signs in the 158
  real joins. This is done outside the repository and stays open until then. (2026-12-31, lead ruling 582: MG-5384 carries this measurement; MG-4251
  is complete without it.)

## Assumptions

- Research's proposal is the base (checks X with P, U3, Y, Z and T of its script). `BAR` lines are left out of `line_twice`, because MG-4250 lets the same
  empty `BAR` line stand twice and holds every other one.
- The number of bars of a part comes from the program's own chart reader, where research's script counts by itself and gives up on some lines. So the
  numbers of SC-006 can differ a little from research's table.
- Research looks at the whole part at the cut for `drum_rows`, `empty_bar` and `line_twice`, not only at the two lines beside the cut. The measured price
  belongs to that, so this feature does the same.
- "Hold by default" is a later decision with its own item or an amendment; the setting stays then as the way to switch a check off.
- The setting makes sense only where joins happen: in a lane of Claude Code that allows continued answers.
