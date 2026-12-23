# Feature Specification: Joining a continued song never drops a section (MG-4199)

**Feature Branch**: `feat/mg-4182-one-reading`

**Created**: 2026-12-22

**Status**: Draft

**Input**: "Joining a continued song never takes out a section the song repeats on purpose." Ledger row MG-4199; found by the damage
test of MG-4182, which joined 3 undamaged cuts into a song that was two sections short.

## Clarifications

### Session 2026-12-22

No person was asked. Each answer is the careful and reversible default, or research's ruling where named.

- Q: Must every repeated section be held, or may the runner decide when the lines after it differ? → A: Always held. The text cannot show
  whether the section was meant twice (FR-001).
- Q: What counts as "lines that come again" when the repeat is very short? → A: As in MG-3912: fewer than 12 characters in all are no repeat.
  Then nothing is taken out, both copies stay in the song, and it is not held for this reason (FR-001).
- Q: Which first line counts for a restart, and may it differ in spaces? → A: The first line with text of the whole answer, equal character
  by character (FR-005; research's ruling).
- Q: Is a last reply that begins with `SONG` always a new start? → A: No. When the earlier replies hold a `CHART` line and no `SONG` line, the
  cut lies between the two, and the texts are joined. When they hold neither, the last whole song is used alone, as before (FR-007).
- Q: Are songs that the earlier rule made corrected? → A: No. They are only listed; a person decides about each (FR-009).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A repeated section is never taken for a mistake (Priority: P1)

A long song reaches Claude Code's output limit and goes on in a second reply. The song has the form Verse, Chorus, Verse, Chorus, and
both pairs are written with the same lines. The cut lies between the pairs. Before this feature the second pair was taken for lines
written twice and was removed. The song then counted as complete, and only a warning showed that something was gone.

**Why this priority**: music is lost although every line of it was delivered and paid for.

**Independent Test**: join two invented replies of such a song and look at the outcome.

**Acceptance Scenarios**:

1. **Given** a first reply that ends with a Verse and a Chorus and a line break, **When** the next reply begins with the same Verse and
   Chorus, **Then** the song is held and the reason names the section line that comes again.
2. **Given** the same two replies without the line break at the end of the first, **When** they are joined, **Then** the song is held in
   the same way.
3. **Given** a first reply whose last line is unfinished and whose lines before it hold a whole section line, **When** the next reply
   begins again at that section line, **Then** the song is held too, because a person must decide.
4. **Given** a run that does not allow continued replies, **When** one reply arrives in several texts of this form, **Then** the same rule
   holds.
5. **Given** a song held for this reason, **When** a person looks at its folder, **Then** every reply is there as it came and nothing was
   sent again; **When** the person accepts the join, **Then** the song holds both copies of the section.

---

### User Story 2 - Real repeats are still joined (Priority: P1)

The next reply writes the last few lines again before it goes on. No section line is among them. A person need not look at these songs.

**Why this priority**: holding every repeat would give people needless work.

**Independent Test**: the earlier join cases, unchanged, give the earlier results.

**Acceptance Scenarios**:

1. **Given** a repeated end without a section line that MG-3912 joins once, **When** it is joined, **Then** the result is the same as before.

---

### User Story 3 - A song that starts over is used alone (Priority: P1)

The last reply does not go on. It writes the whole reply again from its very first line, up to the end of the song.

**Why this priority**: it is the one real case of this kind among the songs made so far (g924 cell 2). Holding it, or joining it to the
earlier part, would both be wrong.

**Independent Test**: join an invented first part and a complete second text with the same first line.

**Acceptance Scenarios**:

1. **Given** a first part of an answer, and a last reply that begins with the first line with text of the whole answer, holds a
   `SONG` line and ends with `END OF SONG`, **When** the replies are joined, **Then** the last reply is the song, the earlier ones are set
   aside, and the record says so.
2. **Given** the same without `END OF SONG`, **When** the replies are joined, **Then** the song is held.
3. **Given** a complete last reply with a `CHART` line above `SONG`, and an earlier reply that holds a `SONG` line, **When** the replies are
   joined, **Then** the last reply is used alone, as one that begins with `SONG` is. The same holds when the earlier replies hold only comments.
4. **Given** a cut between the `CHART` line and the `SONG` line, so that the earlier replies hold a `CHART` line and no `SONG` line, **When** the replies are
   joined, **Then** this is a cut like any other and no restart; the `CHART` line stays in the song.

---

### User Story 4 - Songs made before are looked at (Priority: P2)

The earlier rule was in use. The person who keeps the songs wants to know which of them lost a section.

**Why this priority**: a song that is two sections short can be in the collection without anybody noticing.

**Independent Test**: a read-only list by run and cell.

**Acceptance Scenarios**:

1. **Given** the run folders of the songs made with the earlier rule, **When** they are read, **Then** every joined song whose removed lines
   hold a section line is listed by run and cell, without titles, and no file in those folders is changed.

### Edge Cases

- One section alone comes again (Chorus, Chorus): held, like a pair.
- Only a very short section line comes again (`SECTION A`, 9 characters): no repeat; both lines stay and nothing is taken out.
- The restart rule and the hold both fit: the restart rule is asked first, because a reply that starts over also repeats its sections.
- A line of notes that MG-3912 holds is among the lines too: the song is held, and the reason names the first such line.
- The last line before the cut is an unfinished section line, and the next reply writes that line in full: held. The two copies cannot be
  told from the start of a second, equal section.
- A held song: `factory accept-join` works on it as on every other held seam. It puts the texts together exactly as they came.
- Three or more replies: the hold applies at every seam. Only the last reply can be a restart.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When a `SECTION` line is among the lines that come again at a seam, the cell MUST be held with `factory.seam_unresolved`, and no
  line may be taken out. This holds with and without a line break at the cut. Repeated text of fewer than 12 characters in all is no repeat
  (MG-3912): it stays in the song twice and does not hold the cell for this reason.
- **FR-002**: The reason MUST name that section line and MUST say that it can be the same section played a second time.
- **FR-003**: FR-001 MUST hold for every join by the runner, with and without `allow_continuation`.
- **FR-004**: Repeated lines without a `SECTION` line MUST be joined or held exactly as MG-3912 FR-028 says.
- **FR-005**: When the last reply begins with the first line with text of the whole answer, holds a
  `SONG` line and ends with `END OF SONG`, the last reply MUST be taken alone under the rule name `restart`. The record MUST name the earlier
  replies as set aside, in runs with and without `allow_continuation`. This MUST be decided before repeated lines are looked for.
- **FR-006**: When the last reply begins as in FR-005 but is not a whole song, the cell MUST be held.
- **FR-007**: In a run with `allow_continuation`, a last reply that starts the song again from its header MUST be recognised also when a `CHART`
  line stands above `SONG`. In every run, FR-005 and this requirement MUST NOT apply when the earlier replies hold a `CHART` line and no
  `SONG` line: the cut then lies inside the song's header, and the texts are joined.
- **FR-008**: The replies MUST stay stored as they came, so that a held song can be judged later. Nothing is sent again.
- **FR-009**: Songs made before MUST NOT be changed. Those whose removed lines hold a section line MUST be listed by run and cell, without titles
  and without writing into the run folders.
- **FR-010**: The command reference, and MG-3912 FR-028 by an amendment, MUST say what this rule changes.
- **FR-011**: The tests MUST use invented charts only, and the test of FR-001 MUST fail with the earlier rule.

### Key Entities

- **Lines that come again**: the last lines before a cut with which the next reply begins.
- **Restart**: a last reply that writes the whole answer again from its first line.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the damage test of MG-4182, 0 undamaged cuts are joined into a song that differs from the whole one; before, there were 3.
- **SC-002**: 100% of the earlier join cases without a section line give the same result as before.
- **SC-003**: 0 songs are sent again because of this rule.
- **SC-004**: For every run folder with songs joined by the earlier rule, a person can read whether a section was lost.
- **SC-005**: A person who reads the command reference or the rule of MG-3912 finds what holds a song with a repeated section and what a
  restart is, without reading the code.

## Assumptions

- The ruling is research's of 2026-12-22. It confirms the hold and adds the restart. It replaces the words "section lines" in MG-3912
  FR-028 (b).
- Whether a repeated section is meant or was written twice cannot be told from the text. A needless look by a person costs less than a
  lost section.
- For FR-009, research read the joined songs of f200; the other run folders are read by the agent of this feature.
- A cut inside a line without repeated lines is the subject of MG-4182 and is unchanged here.
