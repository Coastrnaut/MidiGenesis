# Feature Specification: MG-3378 Note, pedal-sustained and arrangement durations reported separately (near MG-1055)

**Feature Branch**: `feat/spec-ahead-3` (spec directory `3378-mg-3378-full-review-capability-mg-1055`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-3378 Wrong-target asks near MG-1055: asks the full review kept that no batch row carried.
AC-1: note, pedal-sustained and arrangement durations reported separately [pending_amend CX016-0309]."

**Context**: MG-1055 (pass) gives the inspector findings; its `note.hanging` finding reports a note that the import closed
at the end of its track. MG-3056 (pass) gives the playing report, which states, per pitched track, shares of the time
(sounding, pedal_held, shortened, rest). Neither states, in beats and seconds, how long the notes are written to sound, how
long the sustain pedal alone holds them, and how long the arrangement (song or scope) is. A reader can then mistake a
hanging note's imported length, or pedal sustain, for the song's length. This feature reports the three as separate
numbers, never summed into one "duration".

## Clarifications

### Session 2026-12-22

Autonomous spec-ahead run: documented reversible defaults under the owner's standing authorization (decisions 311 and 323), not owner approvals.

- Q: Does pedal down before a track's first note, or after a gap the report calls a rest, count as pedal-sustained time?
  → A: No (changed 2026-12-31): see the session of that day.
- Q: Where do shortened gaps (between notes in a phrase, no pedal) go? → A: In neither: they stay the MG-3056 shortened
  share.
- Q: Does the report's one-sentence text change? → A: Yes, it adds one clause per track ("notes sound N beats, the pedal
  holds M more; the arrangement is K beats"); the CLI JSON only gains fields.

### Session 2026-12-23

- Q: Does the pedal-sustained time include pedal down before the track's first note? → A: No (changed 2026-12-31): see the session
  of that day.

### Session 2026-12-31

Research's outside read of 2026-12-25 (group YTT); its sentences are taken over.

- Q: Does a pedal that holds nothing count? → A: No. Only a pedal that was already down when the last sounding note ended, until it
  is lifted, the next note starts or the scope ends (FR-001).
- Q: Must beats and percentages agree? → A: No: with a change of metre they need not, and the report says so (FR-003).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The playing report gives three separate lengths (Priority: P1)

A musician or agent reads the playing report for a song or a scope. For each pitched track it shows the written note
time (when at least one note of the track sounds by its written length) and the pedal-sustained time (when no note sounds
by its written length and the pedal, already down when the last note ended, still holds it); for the report it shows the arrangement
length of the scope. Each is given in beats and in seconds.

**Why this priority**: the full review's ask; it is the measuring basis for the finding in US2.

**Independent Test**: A fixture of 8 bars of 4/4 with a 4-beat piano note followed by 2 beats of pedal, whose last section
ends at beat 32 after the last note, reports note 4 beats, pedal-sustained 2 beats and arrangement 32 beats for the piano, each in its own field.

**Acceptance Scenarios**:

1. **Given** a track with pedal down after its notes, **When** the report is made, **Then** note and pedal-sustained
   times are separate fields and the note time does not include pedal time.
2. **Given** a song whose last section ends after its last note, **When** the report is made, **Then** the arrangement
   length is the scope's length (to the section end), not the last note's end.
3. **Given** a scope (track and tick range), **When** the report is made, **Then** all three are measured inside the
   scope.
4. **Given** a pedal pressed only after the note has ended (D5), or down only before and during the first note (D6), **When** the report is
   made, **Then** the pedal-sustained time is 0. **Given** a pedal pressed on the tick where the note ends, **When** the report runs, **Then** it counts from that tick
   (backlog.mg_3378.ac01_planted).
5. **Given** a scope that starts after the note's end, **When** the pedal has held that note since before its end (D7), **Then** the time from
   the scope's start to the lift counts; **When** the pedal was pressed in the silence before the scope (D8), **Then** the pedal-sustained
   time is 0 (backlog.mg_3378.ac01_planted).

---

### User Story 2 - The hanging-note finding gives three separate lengths (Priority: P1)

When the import closed a dangling note at the end of its track, the `note.hanging` finding states the note's length as
imported, its length after the proposed repair, the pedal-sustained time after the proposed end, and the arrangement
length, as separate fields with one sentence that says the imported length is not the song's length.

**Why this priority**: the MG-1055 finding is where the confusion arises (the ask is placed near MG-1055).

**Independent Test**: The MG-1055 hanging-note fixture shows imported, repaired, pedal-sustained and arrangement beats as
separate values; the repair preview is unchanged.

**Acceptance Scenarios**:

1. **Given** a hanging note with a proposed repair, **When** findings are listed, **Then** the four values are separate
   and the imported length is not reported as the arrangement length.
2. **Given** a hanging note that matches no single note (the not-located case), **When** findings are listed, **Then**
   only the arrangement length is given and the note lengths are absent (not zero).

### Edge Cases

- No pedal on a track: pedal-sustained time is 0.
- A drum track: left out of the playing report as before (hit length means nothing).
- Tempo changes: seconds follow the song's tempo map; beats follow its meter.
- Empty scope: the report stays empty as before.
- Stored projects replay unchanged; the report and findings are read-only.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The playing report MUST give, per pitched track, `note_beats`/`note_seconds` (time at least one note sounds
  by its written length inside the scope) and `pedal_sustained_beats`/`pedal_sustained_seconds`. The pedal-sustained time is the time
  after a note has ended during which the pedal, already down when the last sounding note ended, stays down without a lift, until
  the next note starts or the scope ends. Pedal pressed later in a silence, or before the first note of the track, counts 0. A pedal
  pressed on the tick where the note ends counts as down. The state at the start of a scope is read from the whole track. The share
  `pedal_held` of MG-3056 keeps its meaning and may be larger. Per track, `note_beats` + `pedal_sustained_beats` is at most
  `arrangement_beats`.
- **FR-002**: The playing report MUST give one `arrangement_beats`/`arrangement_seconds` for the scope: from its start to
  its end, where the song end is the later of the last note end and the last section end.
- **FR-003**: A field MUST NOT sum note, pedal-sustained and arrangement time into one duration; the report's text appends, after
  its existing sentence, one clause per track naming them separately ("notes sound N beats, the pedal holds M more; the arrangement is K beats").
  `about` says: beats are counted in the written beat of each bar; the percentages are shares of ticks, so with a change of
  metre the two need not agree.
- **FR-004**: The `note.hanging` finding that locates its note MUST add `imported_beats`, `repaired_beats`,
  `pedal_sustained_beats` (from the proposed end until the pedal lifts or the song ends, whichever comes first; 0 when the pedal is up at
  the proposed end. It is about this one note, so the start of a next note doesn't end it, unlike in FR-001) and `arrangement_beats`, with one sentence that the imported length is not the length of the
  song; the not-located case MUST add only `arrangement_beats`.
- **FR-005**: The existing fields, shares and the repair preview MUST stay unchanged. Exactly two golden results change, both explicitly:
  - tests/fixtures/inspector_findings/hanging_note.findings.json, lines 19 and 20 (core.inspector_findings, the MG-1055 fixture). Old: `durations`
    has the four numbers and no `text`; line 19 is `"repaired_beats": 1.0`. New: line 19 ends with a comma, and line 20 is `"text": "the imported length runs to where the import closed the note; it is not the length of
    the song"`. The four numbers stay. Why: the sentence of FR-004.
  - tests/cli/studio/album_export/r6_studio_analyze_composite.cmake, lines 117 and 118 (cli.r6_studio_analyze_composite): the SHA-256 of
    the whole `midigenesis analyze` output of a song that the test makes (`generate --preset techno --seed 7`). `_pin_legacy`, old
    `63468d6dcd15161d7b945c06094b1f57f017a22fd47d2e0cc8985d87f00f7c70`, new
    `aebcf255c07ecd09405cc0881bfd5e11ed54a341800d177611e14d0ce6be10c3`. `_pin_legacy_jazz` (with `--weights jazz`), old
    `865ec9eb0ce5a5587c394c93bca1bc7d3c6122bfd78d349f7d9083b5c6b9bacf`, new
    `b788e1ece82aa87408ee23f93c3569abf4268d127355fb9276bd80e69f3bc7f2`. The old values stay in the file as version 6. Why: the `about` text
    of FR-003; it is the only difference, because this song has no pedal. With the old text put back both outputs have the old values.
  No song sounds different: both reports only read a song's notes, and this feature changes no composer, no player and no export.
- **FR-006**: Everything is read-only, deterministic and offline; no provider call or spend; nothing is saved.
- **FR-007**: No metric, CHART or metric-registry row is added (decision 325); these are report fields only.
- **FR-008**: Tests `backlog.mg_3378.ac01_playing`, `backlog.mg_3378.ac01_hanging` and `backlog.mg_3378.ac01_planted` MUST
  cover US1, US2 and planted faults (pedal time counted inside note time; arrangement taken from the last note end; one
  summed field; imported length reported as arrangement length). Planted D5: note beats 0-4, pedal down 5-7: 0 beats. D6: note beats
  4-8, pedal down 0-6: 0 beats. D7: note beats 0-4, pedal 0-6, scope from beat 4: 2 beats. D8: note beats 0-4, pedal
  5-8, scope from beat 6: 0 beats. D5, D6 and D8 fail with the `pedal_held` rule, which was the rule before (2, 4 and 2 beats). D7 doesn't
  tell the two rules apart, both give 2: it guards against a rule that looks only inside the scope (0 beats).

### Key Entities

- **Playing track**: adds note time and pedal-sustained time (beats, seconds).
- **Playing report**: adds arrangement length (beats, seconds).
- **Hanging-note finding**: adds imported, repaired, pedal-sustained and arrangement beats.

## Success Criteria *(mandatory)*

- **SC-001**: In every fixture, note time + pedal-sustained time never exceeds the arrangement length, and each is a
  separate field (0 summed fields).
- **SC-002**: The four planted wrong reports are each rejected (4 of 4), and D5 to D8 give 0, 0, 2 and 0 beats.
- **SC-003**: Existing playing-report, inspector and analysis tests pass with only the two golden changes named in FR-005.
- FR-006 and FR-007 have no measure of their own and hold by construction: both reports are functions of a song in memory. They make no
  provider and write nothing, and the change adds no row to the metric registry and nothing to the CHART.

## Assumptions

- The CX016-0309 trace is not in the repository; the ask's wording (three durations reported separately) is taken
  literally and placed in the two reports that state lengths near MG-1055.
- Size: about 2-3 hours; no split needed.
- The proposed repair of a hanging note can be longer than the note as imported. That is the one-beat rule of MG-1055 (pass) and
  needs an id of its own; this feature doesn't change it.
