# Feature Specification: Odd-meter tempo map, common origin and one conductor in the production MIDI pack

**Feature Branch**: `round8/mg-1037-1041-smf` (group G9; spec folder `specs/1039-mg-1039-odd-meter-tempo-map-common`)

**Created**: 2026-12-09

**Status**: Draft

**Input**: MG-1039 (Round 8, handle F11-3, group G9, wave 2). Round 8 plan entry in
`docs/lab/engineering/rounds/round8/round8-plan.md`; acceptance R8F11-AC04, R8F12-AC01 and R8F12-AC03
(round8-master-plan.md section 6). Predecessors MG-1010 (present on the branch) and MG-1038. Shared-file order S16:
this feature is the first writer of the production export source in Round 8 (then MG-1040, MG-1091, MG-1077).

## Clarifications

### Session 2026-12-09

Autonomous run: each answer is the recommended reversible default.

- Q: Does "same conductor" include the conductor track's name, which each stem sets to its part name so a DAW shows
  it? → A: No; the conductor compare ignores track-name events and compares tempo, meter, key, marker and text events
  at their ticks (the existing oracle compare `conductor_events` with names stripped).
- Q: How is "each stem ends at the song's end" measured? → A: As the file's last end-of-track tick (the latest
  end-of-track of its tracks); the conductor carries the song end, so every stem file ends at the song end tick even
  when its own track ends earlier.
- Q: Which tool computes the expected bar starts and seconds? → A: None: they are typed by hand in the expectation
  file from the rule (bar length = numerator x 4/denominator x 480 ticks; seconds = sum of ticks x us_per_quarter /
  480 / 1e6), and the independent oracle computes the file's values for comparison.
- Q: What does the host note say exactly? → A: "Tempo and time-signature changes are written to the song file and to
  the conductor track of every stem. Whether a DAW applies them when only a stem is imported depends on the DAW;
  import the song file first to set the project tempo map (pending human validation)."
- Q: Which fixture holds the "multiple tempo and meter changes" of User Story 3? → A: A second fixture extending the
  first: tempo 120 at bar 1, 90 at bar 3, 140 at bar 5; meter 7/8 at bar 1, 4/4 at bar 3, 5/4 at bar 5; six bars.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Odd-meter song lands on the right beats (Priority: P1)

A producer exports a song that starts in 7/8 for two bars, then changes to 4/4 with a tempo drop from 120 to 90
BPM at bar 3. In the DAW every note must sit on the beat where it was written, in the song file and in every stem.

**Why this priority**: R8F11-AC04; a wrong tempo or meter map shifts every later note.

**Independent Test**: Export the fixture; an independent reader rebuilds bar positions and seconds from the file's
own tempo and meter events and compares them with hand-calculated values.

**Acceptance Scenarios**:

1. **Given** the fixture (480 ticks per quarter; 7/8 bars 1-2, 4/4 from bar 3; 120 BPM, 90 BPM from bar 3), **When**
   it is exported, **Then** the file's meter events are 7/8 at tick 0 and 4/4 at tick 3360, the tempo events are
   500000 microseconds per quarter at tick 0 and 666667 at tick 3360, and bar 3 starts at tick 3360 = 3.5 s and bar 4
   at tick 5280 = 6.166668 s (hand-calculated, 1 microsecond tolerance).
2. **Given** a note written at bar 2 beat 4 (eighth-note beats in 7/8: tick 1680 + 3 x 240 = 2400), **When** exported,
   **Then** the independent reader finds it at tick 2400 in the song file and in its stem.
3. **Given** a planted file with the right tempo and meter events but one note moved by one tick, **When** the
   check runs, **Then** it fails and names the note (wrong event ticks with right metadata do not pass).

---

### User Story 2 - Stems line up when dropped in at bar 1 (Priority: P1)

A producer drags four stems into a DAW at bar 1. A track that is silent for its first two bars must still start
two bars later, not at bar 1, and all stems must share the song's tempo and meter.

**Why this priority**: R8F12-AC01; stripped leading silence is the most common stem alignment defect.

**Independent Test**: Export a four-track fixture with one track silent for bars 1-2 and tracks of different
lengths; the independent reader checks each stem's note ticks against the song file and the conductor of every stem
against the song's.

**Acceptance Scenarios**:

1. **Given** Drums whose first note is at bar 3 (tick 3360), **When** the pack is exported, **Then** the Drums stem's
   first note is at tick 3360 and `stems.json` records `first_tick` 3360 for it.
2. **Given** the four tracks Drums (channel 10, first note bar 3, last bar 5), Bass (bars 1-3), Keys (bars 1-4, with
   the bar 2 beat 4 note) and Lead (bars 1-5), **When** exported, **Then** every stem's notes have the same absolute
   ticks as the same track in the song file, and every stem ends (end-of-track) at the song's end tick.
3. **Given** the pack, **When** the conductor (track 0) of each stem is compared with the song file's, **Then** the
   tempo, meter, key and marker events are identical (one conductor for the pack).
4. **Given** the pack, **When** names are compared, **Then** each stem's track name and file name match the part
   name and role recorded in `stems.json`, in the song's track order.

---

### User Story 3 - The tempo map is documented and its host limits stated (Priority: P2)

The pack's metadata and import checklist list every tempo and meter change with tick and bar, and state what a DAW
may do with stems that carry tempo changes, without claiming a host behavior that was not observed.

**Why this priority**: R8F12-AC03; unsupported host metadata must be documented, not silently asserted.

**Independent Test**: Export the fixture with three tempo changes and two meter changes; `stems.json` and the
checklist list each change with tick and bar; the checklist states the host note.

**Acceptance Scenarios**:

1. **Given** the fixture, **When** exported, **Then** every meter entry of `stems.json` has `tick`, `bar`,
   `numerator` and `denominator`, and every tempo entry has `tick`, `bar` and `us_per_quarter` equal to the file's
   events.
2. **Given** the checklist, **When** read, **Then** each meter line names its bar as well as its tick, and one line
   states that tempo and meter changes are written to the song file and to the conductor track of every stem, and
   that whether a DAW reads them from a stem is host-specific and recorded as pending human validation.
3. **Given** a planted `stems.json` whose meter bar differs from the file's events, **When** the check runs, **Then**
   it fails.

### Edge Cases

- A meter change that is not at a bar line cannot exist (the product stores meters per bar); the test does not need it.
- A tempo with a non-integer microsecond value (90 BPM) is written rounded to the nearest microsecond; seconds are
  computed from the written value.
- A track with no notes at all is excluded as `empty` (existing behavior) and has no stem; it does not move others.
- A muted track excluded with `excludeMuted` keeps the other stems' ticks unchanged.
- A composition with a single tempo and 4/4 keeps today's bytes except for the documented checklist and metadata
  additions.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The song file and every stem MUST share one conductor: the conductor track of each stem MUST hold the
  same tempo, meter, key, marker and text events at the same ticks as the song file's (track-name events excepted,
  Clarifications).
- **FR-002**: Stems MUST keep absolute ticks from the song origin (tick 0); leading silence MUST NOT be removed and no
  stem may be shifted.
- **FR-003**: Each stem file MUST end at the song's end tick (its latest end-of-track, Clarifications), whatever the
  track's last note.
- **FR-004**: `stems.json` meter entries MUST carry the bar number (1-based) of the change in addition to tick,
  numerator and denominator.
- **FR-005**: The import checklist MUST list each meter change with tick and bar, and MUST state the host note of
  User Story 3 scenario 2 (documented, pending human validation, never claimed as passed).
- **FR-006**: An independent check MUST rebuild bar starts and seconds from the exported file's own tempo and meter
  events and compare them with hand-calculated values (ticks exact, seconds within 1 microsecond).
- **FR-007**: The check MUST compare every stem's notes with the song file's notes of the same track (absolute
  ticks, pitch, velocity) and every stem's conductor with the song's.
- **FR-008**: Expected values MUST be hand-written before code; planted wrong values (a note moved one tick, a
  stripped leading silence, a wrong meter bar) MUST be rejected.
- **FR-009**: The SMF bytes of the song file and the stems MUST NOT change for any existing fixture (only
  `stems.json` and the checklist gain text).

### Key Entities

- **Conductor**: tempo, meter, key and marker events of track 0.
- **Stem**: the conductor plus one composition track, at absolute ticks.
- **Timebase record**: tempo and meter lists in `stems.json` with tick and bar.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of hand-calculated bar starts and seconds match the exported files.
- **SC-002**: 0 stems with shifted notes or a different conductor from the song file.
- **SC-003**: Every tempo and meter change appears in `stems.json` and the checklist with tick and bar.
- **SC-004**: Every planted wrong value is rejected; no existing song or stem byte changes.

## Assumptions

- The production MIDI folder is the producer pack (planning note open question 2); the bundle is out of scope here.
- Existing behavior already shares the conductor and keeps absolute ticks; this feature proves it with an
  independent check and adds the bar to meter entries and the host note. If the check finds a defect, the fix is in
  scope.
- `stems.json` keeps version 2 here (the added `bar` field is additive); MG-1040 moves it to version 3 with clips.
- The host note is text only; real DAW behavior stays a human validation item.
