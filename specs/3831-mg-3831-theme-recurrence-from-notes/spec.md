# Feature Specification: Theme and hook recurrence read from the notes (MG-3831)

**Feature Branch**: `feat/g-open-points`

**Created**: 2026-12-21

**Status**: Draft

**Input**: User description: "MG-3831 Theme recurrence without tags: returns by notes, marked hooks, realised intervals, declared hooks (AC-2 to AC-6 of MG-2589, extends the passed MG-615, source R8-316). CHART-read metrics are unchanged (decision 325)."

## Clarifications

### Session 2026-12-21

(Answered with documented defaults under the standing rule to resolve reversible choices without asking.)

- Q: How exact must the rhythm of a return be? → A: The distances between note starts keep the theme's proportions, each within a sixteenth of a quarter note after scaling to the played length; one scale factor (as recorded, half or double) for the whole place. Note lengths are not compared.
- Q: A recorded theme does not keep its rests. Is a longer gap between two starts a mismatch? → A: No, when the note before the gap stops where the theme's note stops; otherwise yes.
- Q: What does a place at the end of a section that is cut off count as? → A: It is not a place; only whole statements count, so an untagged coincidence of three notes is never a return.
- Q: Which recorded theme is "named as hook"? → A: The first recorded theme whose name holds the word "hook" in any case; else the first recorded theme of two or more notes.
- Q: May a mark use one part only? → A: Yes, one part and one bar range; marking again replaces the mark.
- Q: Where does an untagged song with a recorded theme fall for the repeated/not repeated outcome? → A: The outcome over untagged figures is always given; a theme's own values are listed beside it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See a theme come back even when nothing is tagged (Priority: P1)

A writer (a person, Claude or Qwen) asks how often the theme of a song comes back. Until now the answer reads only notes that carry a theme tag, so a return played by hand, or copied to another part, is not seen. The new recurrence report reads the notes themselves: it finds each place where a part plays the theme, in the same key or moved up or down, and says in how many sections the theme is heard.

**Why this priority**: A return that is heard but not counted gives the writer a wrong picture of the form.

**Independent Test**: A four-section song with a recorded theme played in sections 1, 3 and 4 (section 4 a fourth higher), all tags removed. The report names three sections (`backlog.r8_316.ac02`, `backlog.r8_316.ac04`).

**Acceptance Scenarios**:

1. **Given** a song whose theme is recorded but whose notes carry no tag, **When** the report runs, **Then** each place that plays the theme is listed with its part, bar and section, and the share of sections that play it is given. (AC-1)
2. **Given** a theme that returns moved by a constant number of semitones, **When** the report runs, **Then** the moved place counts as a return and its shift is named. (AC-3)
3. **Given** a section whose notes carry the theme's tag but play another figure, **When** the report runs, **Then** that section is not counted. (AC-3)

---

### User Story 2 - Mark the hook by hand (Priority: P1)

The writer hears the hook of the song in some bars and marks them. From then on the hook figures of the report are measured on those bars: how much of the song plays the hook, how exactly it comes back, and how much the rest of the melody differs from it. The mark is stored with the song and can be removed.

**Why this priority**: The automatic guess (the first notes of the first chorus) is wrong for a song whose hook is elsewhere, and only the writer knows.

**Independent Test**: A song with two figures, one in the first chorus and one in the intro that returns three times. Without a mark the hook figures describe the chorus figure; after the intro is marked they describe the intro figure (`backlog.r8_316.ac03`).

**Acceptance Scenarios**:

1. **Given** a song without a mark, **When** the writer marks a bar range of one part, **Then** the mark is stored with the song and no note changes. (AC-2)
2. **Given** a marked song, **When** the report runs, **Then** the hook is the marked notes, the report says "marked by hand", and the values differ from those of the unmarked song. (AC-2)
3. **Given** a marked song, **When** the mark is removed, **Then** the report is the one the song had before the mark. (AC-2)
4. **Given** bars that hold fewer than three notes of the part, or a part that does not exist, **When** the writer marks them, **Then** the mark is refused with a reason and nothing changes.

---

### User Story 3 - Recurrence of the declared hook only (Priority: P2)

The song says what its hook is: by the hand mark, or else by a recorded theme (the one named as hook, else the first recorded one). The report measures how often this hook comes back, and does not count another figure that repeats more often.

**Why this priority**: Without it the busiest figure, for example an accompaniment pattern, is taken for the hook.

**Independent Test**: A song with a declared hook played twice and a different riff played eight times; the hook value is two places, not eight (`backlog.r8_316.ac05`).

**Acceptance Scenarios**:

1. **Given** a declared hook and another figure that repeats more often, **When** the report runs, **Then** the count, the sections and the share are those of the declared hook, and the report names where the declaration comes from. (AC-4)
2. **Given** a song with no mark and no recorded theme, **When** the report runs, **Then** the hook is reported as not declared, with no value.

---

### User Story 4 - An imported file without any tag (Priority: P2)

A person imports a MIDI file. It has no themes and no tags. The report says whether a melodic figure comes back in it: "repeated", with the places, or "not repeated". It says "unknown" only when there are too few notes to tell.

**Why this priority**: Today every such file is "unknown", which says nothing.

**Independent Test**: An imported file with a six-note figure that returns twice, once moved; and a control file of the same length whose notes hold no figure twice (`backlog.r8_316.ac06`).

**Acceptance Scenarios**:

1. **Given** an untagged import with a figure that returns, **When** the report runs, **Then** the outcome is "repeated" with the figure and its places. (AC-5)
2. **Given** an untagged import with no figure that returns, **When** the report runs, **Then** the outcome is "not repeated". (AC-5)
3. **Given** an import with fewer notes than two figures, **When** the report runs, **Then** the outcome is "unknown" with the reason.

### Edge Cases

- A part with chords is read by its highest note at each start. Drums and percussion are never read.
- A repeated single pitch, or a run that moves by one and the same step throughout, is not a figure: it would "return" everywhere.
- The same place played by two parts at once is one place per part; a section counts once.
- A song without sections: places are listed; the share of sections is absent.
- A theme recorded with fewer than two notes, or with a rhythm that is not recorded: the interval comparison is used alone when the theme has at least two notes; with fewer the theme is "not checkable".
- A theme recorded in scale steps that returns on another step of the scale (a sequence) keeps its steps but not its semitones; it counts, and is named "moved in the scale".
- A mark whose part was deleted, or whose bars are empty now: the report says that the mark no longer holds notes and gives no hook value; it does not silently use another hook.
- Two runs on the same song give the same report.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST offer a read-only report of theme and hook recurrence, read from the played notes of every pitched part and independent of theme tags.
- **FR-002**: For every recorded theme the report MUST list each place where a part plays it: part, first bar, section, the shift in semitones when it is constant, whether the match is exact in semitones or in scale steps, and whether the notes carry the theme's tag.
- **FR-003**: A place MUST count as a return when its intervals, as played, equal the theme's intervals and the distances between its note starts keep the theme's proportions (each within a sixteenth of a quarter note, at the recorded speed, half or double speed; a longer distance is allowed only as a rest of at most a whole note, when the note before it stops in time); a constant shift of all pitches MUST NOT change the result.
- **FR-004**: For every theme the report MUST give the number of places, the number of sections with a place, and the realised-interval recurrence (sections with a place divided by sections); a tag alone MUST NOT count.
- **FR-005**: A writer MUST be able to mark the hook by hand as a bar range of one part, to see the mark and to remove it, in the studio window and on the command line. In the window both actions MUST be menu commands, so they work from the keyboard. The mark MUST be stored with the song and MUST NOT change any note.
- **FR-006**: A mark that names no part, a drum part, an empty range or fewer than three starts MUST be refused with a reason, and nothing MUST change.
- **FR-007**: The declared hook MUST be the marked notes when a mark exists, else the recorded theme named as hook, else the first recorded theme that is long enough to compare. The report MUST name which of these it used.
- **FR-008**: For the declared hook the report MUST give: places, sections with a place, recurrence (share of sections), return match (for each later section of the same type as the hook's section, the share of the hook's intervals that the best place there plays; the mean, 0 to 1; absent without such a section) and distinctiveness (1 minus the best such share in the notes of the same part outside the hook's places). Only the declared hook MUST be counted.
- **FR-009**: For every song, also one with no recorded theme and no tag, the report MUST say "repeated" when a figure of at least five notes with at least two different intervals comes back without overlap (moved or not), "not repeated" when none does, and "unknown" only when no part has enough notes for two such figures.
- **FR-010**: No existing metric, report or stored song MUST change; every new value MUST have a new name.
- **FR-011**: The report MUST be deterministic, offline and free of any judgement of quality.

### Key Entities

- **Hook mark**: a bar range of one part that the writer named as the hook; stored with the song.
- **Declared hook**: the notes the report measures, with their origin (marked, theme named as hook, first theme, none).
- **Place**: one statement of a theme, hook or figure in one part.
- **Figure**: at least five notes in a row in one part that come back later.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With every tag removed the report finds all three planted returns out of three (`backlog.r8_316.ac02`).
- **SC-002**: Marking other bars changes the hook values, and removing the mark gives the first values back exactly (`backlog.r8_316.ac03`).
- **SC-003**: A return moved by a fourth counts the same as one in place (`backlog.r8_316.ac04`).
- **SC-004**: With a hook played twice and another figure played eight times, the hook count is two (`backlog.r8_316.ac05`).
- **SC-005**: An untagged file with a returning figure is reported as repeated and the control as not repeated (`backlog.r8_316.ac06`).
- **SC-006**: All existing metric values of the test songs are unchanged.

## Assumptions

- "Hook metrics" are the hook figures of the new report. The two existing hook metrics feed scores that must not change (decision 325), so they keep their rule; the report carries the same two ideas under new names for the declared hook.
- The melody of a part is its highest note at each start, as in the existing melody reports.
- The mark uses whole bars in the command line and the selected bars in the window; the window's selection is what the piano roll and the timeline already offer.
- Out of scope: finding varied or ornamented returns (existing reports do this), and changing the album export's theme check.
- Depends on MG-2589 (within-section and cross-section counts of tagged notes), which stays as it is.
