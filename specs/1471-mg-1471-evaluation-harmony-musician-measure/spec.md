# Feature Specification: located line clash report (section boundaries, unison doubling apart)

**Feature Branch**: `feat/w1-g014-evaluation`

**Created**: 2026-12-18

**Status**: Draft

**Input**: User description: MG-1471 "evaluation: harmony, musician: measure" (source CAP-0148). AC-1: locate line clashes
across a section boundary: the clash location is shown; unison doubling is labelled apart. Test
`backlog.cap_0148.ac01_locate_line_clashe_across_section_bo` [fail: a planted clash report where the locate step is
skipped, so "clash location shown; unison doubling labelled apart" does not hold].

## Clarifications

### Session 2026-12-18

Autonomous run (CLAUDE.md: reversible choices take the recommended option and are recorded as lead decisions).

- Q: How are the interval names written? → A: "minor second" for 1 semitone modulo 12, "major seventh" for 11,
  "unison" for the same pitch and "octave" for a whole number of octaves (the text adds the octave count, e.g.
  "2 octaves").
- Q: Which part is named first in a finding? → A: The part that comes first in the song's track order; its pitch is
  listed first.
- Q: How is a beat counted in odd metres? → A: By the time map's beat at that bar (1-based), with the tick inside the
  beat ignored; the exact tick is kept in the finding.
- Q: What does a text line look like? → A: `<kind> bar <b> beat <n> (<section> | <A> -> <B>): <part1> <pitch1> against
  <part2> <pitch2> (<interval>)`, with pitches as note names (C4 = 60); the last line is
  `clashes: <n>, unison doublings: <u>, octave doublings: <o>`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Find where two lines clash, including at section changes (Priority: P1)

A musician checking a song's harmony wants every place where two parts grind against each other (a semitone or a major
seventh apart while both sound) listed with its location: the bar and beat, the section, and, when the two notes come
from different sections (a note held over the boundary against the next section's first notes), both section names.
Parts that play the same note together (a unison doubling) are not clashes; they are listed apart under their own label
so the musician can see them without mistaking them for problems.

**Why this priority**: It is the acceptance item; a count of clashes without locations, or doublings mixed in with
clashes, is the failure it names.

**Independent Test**: A planted song where a pad note held over a section boundary clashes with the next section's
lead note, and the bass doubles the lead in unison.

**Acceptance Scenarios**:

1. **Given** a pad note held from the last bar of section A into section B and a lead note a semitone away starting at
   B's first beat, **When** the clash report is made, **Then** it lists one clash at B's first bar, beat 1, naming both
   parts, both pitches, the interval (minor second) and the boundary "A -> B".
2. **Given** a bass note at the same pitch as a lead note at the same time, **When** the report is made, **Then** it is
   listed as a unison doubling, not as a clash, with its location.
3. **Given** two notes an octave apart sounding together, **When** the report is made, **Then** they are listed as an
   octave doubling, not as a clash.
4. **Given** a clash inside one section, **When** the report is made, **Then** its location names that section only and
   it is not marked as a boundary clash.
5. **Given** the report's text form, **When** it is read, **Then** every line starts with its kind and location, and the
   clash count excludes doublings.

### Edge Cases

- Drums and percussion parts are never compared (their note numbers are not pitches).
- Two notes of the same part are not a clash between lines.
- Notes that merely touch (one ends exactly when the other starts) do not sound together.
- A pair of notes is reported once, at the first moment both sound.
- A location after the last section is reported with the section "(none)".
- A song with no pitched parts or no overlapping notes gives an empty report with all counts zero; a song without
  sections reports every location with the section "(none)" and no boundary findings.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST compare every pair of notes from two different pitched parts that sound together, and
  classify the pair as a clash (1 or 11 semitones apart, modulo the octave), a unison doubling (same pitch) or an
  octave doubling (a whole number of octaves apart, not the same pitch); other pairs are not reported.
- **FR-002**: Each finding MUST carry its kind, the two parts, the two pitches, the interval name, the moment both first
  sound (tick, 1-based bar and beat), the section at that moment, and the sections where each of the two notes starts.
- **FR-003**: A finding whose two notes start in different sections MUST be marked as a boundary finding and name both
  sections in time order ("A -> B").
- **FR-004**: A summary MUST give the clash count and the doubling counts separately.
- **FR-005**: A text form MUST list one finding per line, kind first, then location, then parts and pitches.
- **FR-006**: The report MUST be read-only, deterministic (findings ordered by time, then part order) and part of the
  Qt-free core.

### Key Entities

- **Line finding**: kind (clash, unison doubling, octave doubling), parts, pitches, interval, tick, bar, beat, section,
  start sections of both notes, boundary flag.
- **Clash report**: the findings, the clash count, the unison and octave doubling counts.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the planted song, the report lists exactly one clash, located at the planted bar and beat with the
  planted boundary, and exactly one unison doubling.
- **SC-002**: 100% of findings carry a bar, a beat and a section name.

## Assumptions

- "Clash" uses the project's existing definition (1 or 11 semitones modulo 12, as in the selective-regeneration
  listening step); tritones and other dissonances are not reported.
- Parts are tracks; a part is pitched unless its role is drums or percussion or it is on the drum channel (10).
- This feature provides the core report and its text form; a command-line or studio view is a later step.
