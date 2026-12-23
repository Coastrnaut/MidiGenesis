# Feature Specification: When two hits of one drum meet on a step, the louder one stays

**Feature Branch**: `feat/mg-4221-louder-hit-stays`

**Created**: 2026-12-23

**Status**: Draft — **blocked after the spec for research's ruling** (see Blocker below); no plan, tasks, tests or code yet

**Input**: Ledger MG-4221 (research, 2026-12-22): "soundingGroups in src/mgl/chart_smf.cpp sorts by start after the small
random timing shift and keeps the later hit, so a soft hit can replace a loud one: 26 snare hits in 10 of 520 finished
songs. Repeated by research on build 1996e5c352, 2026-12-22 (docs/lab/research-review-audit/song-faults-all.md on
research/paper)". Acceptance: AC-1 under a new chart version or setting, two hits of the same drum on the same written
step leave the louder one, in either order of the lines and for any SEED [planted: today's rule]; AC-2 every existing
chart keeps its MIDI bytes without that setting; AC-3 chart check remarks each step where a softer hit replaced a
louder one, for existing charts too, with the lines of both hits; AC-4 song sheets and frozen hashes stay as they are;
the new setting is used only when Music asks for it.

## Blocker (lead's instruction of 2026-12-23)

The lead asked for a check of who reads the writer's note pass before any work: "if the CHART reading (lock r2) or a
recorded hash depends on it, stop after the spec and tell me, research rules on it." Both depend on it:

- **Recorded hashes**: the note pass decides every note of every chart's MIDI file. Every recorded MIDI hash depends on
  it: the chart fixtures' byte-identity hashes, the factory song records' song.mid hashes, the re-proof of archived
  songs (which compares the MIDI hash) and the parity with the original song writer this pass mirrors.
- **CHART reading under lock r2**: the same pass builds the song that the chart check, the chart analysis, the factory
  judge and the v4 target read. So which of two meeting hits survives also changes what the CHART reading measures.

AC-2 and AC-4 already keep every existing chart's bytes when the new setting is off. Still, the reading under lock r2
and the remark of AC-3, which applies to existing charts too, need research's ruling before planning. That covers
whether the remark may be added to records the CHART reads, and whether the new setting is a chart version or a build
option. The work stops here until that ruling.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The louder hit stays under the new setting (Priority: P1)

Music writes a chart where two lines strike the same drum on the same step, one loud and one soft (for example a
snare accent row and a ghost-note row). With the new setting, the song keeps the loud hit, whatever the order of the
lines and whatever the SEED's small timing shift.

**Why this priority**: the reported fault: an accent the writer asked for is lost to a ghost note in 26 snare hits of
10 finished songs.

**Independent Test**: one made-up chart with a loud and a soft snare on one step, built for 20 SEEDs and both line
orders with the setting on; each MIDI holds the loud hit's velocity on that step.

**Acceptance Scenarios**:

1. **Given** a made-up chart with snare velocity 120 and 40 on the same written step and the new setting on, **When**
   it is built for 20 SEEDs, **Then** every MIDI file sounds that step once, at 120.
2. **Given** the same chart with the two lines in the other order, **When** it is built, **Then** the result is the same.
3. **Given** two equal-velocity hits, **When** it is built, **Then** one hit sounds, as today.

---

### User Story 2 - Existing charts and records stay as they are (Priority: P1)

Every chart built without the new setting gives the same MIDI bytes as the build before this feature, so recorded
hashes, song sheets and frozen records stay valid.

**Independent Test**: the existing chart fixtures and a set of made-up charts with meeting hits are built without the
setting; their MIDI hashes equal those of the build before this feature.

**Acceptance Scenarios**:

1. **Given** any existing chart and no setting, **When** it is built, **Then** its MIDI bytes equal those of the build
   before this feature.
2. **Given** a song sheet or frozen hash, **When** this feature lands, **Then** it is unchanged.

---

### User Story 3 - The check names where a soft hit replaced a loud one (Priority: P2)

A person reading a chart's check sees each step where a softer hit replaced a louder one, with the lines of both hits,
also for charts built before this feature.

**Independent Test**: chart check on the made-up chart without the setting lists the step with both lines; on a chart
without meeting hits it lists nothing.

**Acceptance Scenarios**:

1. **Given** the made-up chart without the setting and a SEED where the soft hit survives, **When** the chart is
   checked, **Then** a remark names the bar and step, the drum and the lines of the loud and the soft hit.
2. **Given** a SEED where the loud hit survives anyway, **When** it is checked, **Then** no remark.

### Edge Cases

- More than two hits of one drum on a step: the loudest stays under the setting; the remark names every line.
- Hits on the same step from a pattern repeated across sections: each sounding step counts once.
- A literal note (exact timing) meeting a shifted one: subject to research's ruling (see Blocker).
- Hits of different drums on one step are never merged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: With the new setting, two or more hits of the same drum on the same written step MUST leave the loudest,
  for every line order and SEED (AC-1).
- **FR-002**: Without the setting, every chart's MIDI bytes MUST equal those of the build before this feature (AC-2).
- **FR-003**: Chart check MUST remark each step where a softer hit replaced a louder one, with the bar, step, drum and
  the lines of all the hits, whether or not the setting is on (AC-3). Whether it applies to records the CHART reads
  waits for research's ruling.
- **FR-004**: Song sheets and frozen hashes MUST NOT change; the setting MUST be used only when Music asks for it (AC-4).
- **FR-005**: Tests use made-up charts only, each AC with its planted fault (today's rule for AC-1).

### Key Entities

- **Meeting hits**: two or more hits of one drum on one written step, from different lines.
- **The new setting**: a chart version or build option (research rules which) that keeps the louder hit.
- **Replacement remark**: the check's remark that a softer hit replaced a louder one.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With the setting, 100% of 20 SEEDs times 2 line orders keep the louder hit; with today's rule planted the
  test fails.
- **SC-002**: Without the setting, 100% of existing chart fixtures and made-up charts keep their MIDI hashes.
- **SC-003**: The remark appears for every step where a softer hit survives, and nowhere else, on a table of at least 10
  made-up charts.
- **SC-004**: No song sheet or frozen hash changes (byte comparison).

## Assumptions

- "Same written step" means the step before the timing shift.
- The research count (26 snare hits in 10 of 520 songs) is research's; it is not repeated here.
- Base: main 86b04d6225. The plan starts only after research's ruling, relayed by the lead.
