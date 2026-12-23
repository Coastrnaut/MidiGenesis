# Feature Specification: Complete joined songs are no longer held by the bar-number rule (MG-4250)

**Feature Branch**: `feat/mg-4250-complete-joins`

**Created**: 2026-12-22

**Status**: Draft

**Input**: Lead, 2026-12-22, after research's page `docs/lab/research-review-audit/seam-damage-test.md` (branch research/paper): "three complete
joined songs are held for nothing by the bar-number rule", and "an M line can be longer than one bar [...] Add up the length of the M and G lines
and divide by the program's own bar length for the METRE".

Words used here. A song that is too long for one reply comes in two or more pieces. The **cut** is the place where two pieces meet. The **bar
rule** (MG-3912 FR-022) looks at the numbers of the `BAR` lines of the joined text: a number that jumps ahead can mean that a bar was lost at the
cut, and a number that comes again can mean that text was repeated. A song against which the rule speaks is **held**: a person must look at it.
A **pattern** is the block that begins with a `PAT` line. Its bars are written as note lines (`M`, `G`, `S`, `N`, `A`) or drum lines, with or
without `BAR` lines between them.

## Clarifications

### Session 2026-12-22

- Q: Is a `BAR` number that lies at or below the counted bars, but above the last `BAR` number, a repeat? → A: No. Writers add a line to a bar that
  they already wrote, as in one of the three real songs. Only a number that a `BAR` line already reached is a repeat (FR-005).
- Q: How does a line count that does not fill whole bars? → A: As the program places it: rounded up, at least one bar. Research's script rounds
  down; the lead asked for the program's own count (FR-003).
- Q: Which number does the rule get, and which songs name it? → A: 2, and 3 since 2026-12-23 (see there), in the record of every song that the rule
  judged, taken or held. Older records stay without a number (FR-008, FR-009).
- Q: Does the new count notice a whole `M` line that comes twice before a `BAR` line? → A: No, and the rule before did not know it either: it held
  such songs only by chance. The check for equal lines belongs to MG-3912 FR-028 and to the next item of the ledger (Edge Cases).

### Session 2026-12-23

The lead decided these after an independent reader had read the code.

- Q: Is a cut right after a `PAT` line a cut of that pattern? → A: Yes. The first `BAR` line after it is judged as at any other cut (FR-015).
- Q: Does the rule notice that the notes of a bar were lost when its `BAR` line still stands? → A: No. The guide says so; nothing in this
  feature changes it (Edge Cases, FR-011).
- Q: Does the line that says how many songs are finished show that some were only joined by the program? → A: Yes, how many of them no person has
  accepted yet. Without such songs the line stays as it is, byte for byte (FR-014).
- Q: Does the rule keep the number 2 after the change for `PAT` lines? → A: No, it gets 3. A shared build with version 2 exists, so records with 2 can
  come at any time, and one number must not mean two rules. Records with 2 stay readable and unchanged, and every reader names the number in the record (FR-016).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A complete song is delivered (Priority: P1)

A person runs a lane. A song comes in two pieces and nothing is missing. Today the rule sees one bar where the writer wrote four `M` lines
without `BAR` lines, so `BAR 4` after them looks like a gap and the song is held. Research found 3 such songs among 158 real joins; all 3 were
complete.

**Why this priority**: each needless hold costs a person's time, and a paid song waits.

**Independent Test**: join three made-up songs with the three shapes and look at the result.

**Acceptance Scenarios**:

1. **Given** a pattern whose bars 1 to 4 are four `M` lines of one bar each and then a line `BAR 4`, **When** the song is cut near that line,
   **Then** the song is joined and delivered.
2. **Given** a song in 7/8 with one `M` line of 28 steps (two bars of 14) and then `BAR 3`, **When** it is cut near that line, **Then** it is
   joined and delivered.
3. **Given** a song in which the line `BAR 3` stands twice with nothing between the two, **When** the cut lies inside one of them, **Then** it is
   joined and delivered with both lines as they came. (When the cut lies exactly between them, the first is taken out as a repeated line, as today.)
   This holds only when nothing is on either line and the part has all its bars (FR-013).

---

### User Story 2 - A lost bar is still noticed (Priority: P1)

A person relies on the rule to find a song in which a bar was lost at the cut.

**Why this priority**: a rule that lets everything pass would deliver songs with holes.

**Independent Test**: join made-up songs with a lost or repeated bar at the cut.

**Acceptance Scenarios**:

1. **Given** the song of User Story 1, scenario 1, but with `BAR 6` instead of `BAR 4`, **When** it is joined, **Then** it is held and the note
   says that a bar may be missing at the cut.
2. **Given** the song of scenario 2, but with an `M` line of 14 steps (one bar), **When** it is joined, **Then** it is held.
3. **Given** a line `BAR 3`, notes, and `BAR 3` again at the cut, **When** it is joined, **Then** it is held as a repeated bar.
4. **Given** a line `BAR 3` twice at the cut in a part with a bar too many or too few, before, after or for its places, **When** it is joined,
   **Then** it is held.
5. **Given** every damaged song that today's tests hold, **When** it is joined, **Then** it is still held.
6. **Given** a song whose first piece ends right after a `PAT` line, with or without the line break, and whose second piece begins with `BAR 2`,
   **When** it is joined, **Then** it is held, because bar 1 may be missing. With `BAR 1` in its place it is joined.
7. **Given** the song of scenario 6, but the second piece writes the `PAT` line again before `BAR 2` (also with the `BARS` line, or with lines from
   above the `PAT` line), **When** it is joined, **Then** it is held. With `BAR 1` in its place it is joined and the lines are there once.

---

### User Story 3 - The record says which rule decided (Priority: P2)

A person compares songs of two builds and wants to know whether the same rule judged them.

**Why this priority**: without it, a held song of an older build cannot be told from one that the new rule holds.

**Independent Test**: read the records of a joined and of a held made-up song, and of one that was stored before the change.

**Acceptance Scenarios**:

1. **Given** a song that the new rule accepts or holds, **When** its record is read, **Then** it names version 3 of the bar rule.
2. **Given** a song stored before the change, **When** it is read, filed or built again, **Then** its record keeps every byte and its messages
   are as before.
3. **Given** a song that version 2 judged, **When** its status, its warnings or its re-proof are read with the new program, **Then** they name version 2,
   and the record keeps every byte.

---

### User Story 4 - The finished songs that nobody has accepted are counted (Priority: P2)

A person reads "delivered 10 of 10" at the end of a run and takes all ten songs for checked. Some of them came in several pieces, and only the rule
has judged where they meet.

**Why this priority**: the rule doesn't show that nothing is missing, so these songs should be listened to first.

**Independent Test**: a made-up run with one joined song; read the line and the status before and after a person accepts the song.

**Acceptance Scenarios**:

1. **Given** a run with a finished song that the program joined from several replies, **When** the person reads the line with the finished songs,
   **Then** the line also says how many of them were joined and not yet accepted by a person, and the status for programs has the number.
2. **Given** the same run after a person accepted that song, or a run without joined songs, **When** the line is read, **Then** it is byte for
   byte the line of before this change, and the number is 0.

### Edge Cases

- Length of a bar: the bar length that the program itself uses for the pattern, from the song's `METRE`, a `metre=` of the pattern (also a sum
  such as 5/8+6/8) and its `unit=`. No table of metres is kept in the rule.
- A line that does not fill whole bars counts as the program counts it when it places the next line: rounded up to whole bars, at least one.
- `BAR 4` after four counted bars is no step back: many writers add a line to a bar that they already wrote. Only a `BAR` number that another
  `BAR` line of the pattern already reached counts as a repeat.
- Blank lines and comments between two equal `BAR` lines do not count as "something between".
- `BAR` lines away from every cut are not judged, as today (MG-4182). They still tell where the bars stand.
- A pattern that is copied from another one (`=`) may leave bars out, as today.
- A pattern with `BARS n` whose last bars are missing at the cut is held as today; the bars counted are those that lines wrote, not the number
  after `BARS`.
- No dialect is known: the bars are counted with either dialect that knows the pattern's lane.
- The program cannot read the pattern's first line: at most one bar of notes counts, as before the change, so that the rule stays strict.
- Songs in three or more pieces: every cut is judged alike.
- Nor does the rule notice that the notes of a bar were lost when its `BAR` line stands: `BAR 3`, the cut, `BAR 4`, or an empty last bar.
- A cut right after a `PAT` line: the pattern has a cut from its first line on. A pattern that left bars out on purpose there, or that has fewer bars
  than its `BARS` line says, is held and a person looks at it.
- A cut right before a `PAT` line: no cut of that pattern. It may begin at any bar, as before.
- The next piece writes the last lines again, a `PAT` line among them: the first copy is taken out, and the pattern has the cut behind that line.
- The next piece is the whole song again, from the `SONG` line on: it is used alone and this rule isn't asked, as before.
- In a pattern without a `BARS` line the rule doesn't notice that its last bars are missing. Finding them belongs to MG-4251.
- A bar written as an `M` or `G` line that comes twice before the `BAR` line at the cut is counted twice and not noticed by this rule. The words of
  the guide say that the rule doesn't show that nothing is missing or repeated.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The bar rule MUST judge only `BAR` lines at a cut, as today.
- **FR-002**: The rule MUST count the bars that were written before such a line in the same pattern, whether they were written as `M`, `G`, `S`,
  `N`, `A` or drum lines, with or without `BAR` lines.
- **FR-003**: The number of bars MUST come from the length of the lines and the program's own bar length for the pattern, never from the number
  of lines.
- **FR-004**: The rule MUST hold a song when the `BAR` number at the cut is more than one above the bars counted so far.
- **FR-005**: The rule MUST hold a song when the `BAR` number at the cut is not above the last `BAR` number of the pattern, except when it is the
  same number and FR-013 allows it.
- **FR-006**: The rule MUST hold a song when a pattern with a cut ends before the bars that its `BARS` line promises.
- **FR-007**: The joined text MUST stay exactly as it is today; the rule only decides whether it is taken.
- **FR-008**: The record of a song that the bar rule judged, taken or held, MUST name the version of the rule: 3. The note of a held song MUST name
  it too.
- **FR-009**: A stored record MUST never be changed, and a record without a version MUST be shown with the same words as today.
- **FR-010**: No song MUST be sent again because of this change; the request text stays as it is.
- **FR-011**: The command guide MUST say how bars are counted, and that the rule still doesn't show that nothing is missing.
- **FR-013**: The same `BAR` line MAY stand twice at the cut only when nothing but the number (and a comment) is on either line, nothing but blank
  lines and comments stands between them, and the part has all its bars: exactly the bars up to the one before are there, every later `BAR` line of the
  part passes the rule, and the part has as many bars as its `BARS` line says or, without one, fills every plain place evenly. A part that no
  `BARS` line and no plain place confirms is held. (The lead's limits of 2026-12-22, 23:15 EST.)
- **FR-015**: A cut on or right after a `PAT` line MUST count as a cut in that pattern: its first `BAR` line and its end are judged by FR-004 to
  FR-006 like at any other cut. A `PAT` line that begins the text after the cut MUST NOT, because a line lost at that cut stood before it, unless
  it repeats a line that the text before the cut already had: then the cut lies behind it. Names that differ only in upper and lower case are
  different patterns.
- **FR-014**: Every line that says how many songs of a run are finished MUST also say how many of them the program joined from several replies and no
  person has accepted, when there are any. Without such songs it MUST stay byte for byte as before. The status for programs MUST hold the number, also when it is 0.
- **FR-016**: Every change of what the rule takes or holds MUST get a new number. The status of a run (text and for programs), the warnings of a joined song
  and the re-proof of a filed song MUST name the number that its record holds, never the number of the running program, and MUST name none when the record has none.
- **FR-012**: The three real songs and their text MUST NOT be copied into the repository. Tests use made-up songs.

### Key Entities

- **Bar count of a pattern**: how many bars the lines before a place have written. Taken from the program's own reading.
- **Version of the bar rule**: a number in the record of a judged song. None: an earlier rule.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The 3 made-up songs with the shapes of the 3 real ones are joined (today 0 of 3).
- **SC-002**: 100% of the damaged made-up songs that today's tests hold are still held, and the 3 new damaged ones are held.
- **SC-003**: With the rule switched off (the planted fault), the tests of the damaged songs fail. So do they with only the "nothing between" part of
  FR-013 switched off, and with only its bar count switched off.
- **SC-004**: Every new record of a judged song names version 3; a record with 2 is shown with 2 by all three readers; 0 bytes of a stored record change.
- **SC-006**: Of the made-up songs with the same `BAR` line twice at the cut, 100% of the complete ones are joined and 100% of the damaged ones are held.
- **SC-007**: The made-up song that lost bar 1 right after its `PAT` line is held (today it is joined), and the same song with bar 1 is joined. The
  same holds when the second piece writes the `PAT` line again.
- **SC-008**: In a run with one joined song the line names 1 such song until a person accepts it, and 0 bytes of the line change in runs without one.
- **SC-005**: Research repeats its test on the 3 real songs with the shared build and reports 3 of 3 joined. This is done outside the repository
  and stays open until then.

## Assumptions

- Research's proposal B5 is the base. It differs in one point on purpose: a line that doesn't fill whole bars counts as the program places it
  (rounded up), where research's script rounds down. The lead asked for the program's own count.
- The new count holds a little less than the old one. In research's test 61 damaged cuts were held by the bar rule alone; the new count keeps 53 of
  them (87%). The five further checks of the next ledger item find 6 of the other 8. This is the price of joining the 3 complete songs.
- One check of today's tests turns around: a `BAR` line that stands twice at the cut with nothing between was held on purpose. It is the third of
  the three shapes and loses nothing, so it is no damaged song in the sense of SC-002.
- The version in the record is a new field; readers that don't know it are not affected.
- Version 2 is the rule of the shared build of commit 751711186f. It differs from version 3 only at a cut right after a `PAT` line.
- The rule before this change is called version 1 in the guide, although it had smaller changes under MG-3912, MG-4182 and MG-4199.

## Out of Scope

- The five further checks for lost lines (a separate item of the ledger).
- Songs that are held today: they are not judged again by themselves. A person can accept them with `factory accept-join`, as today.
