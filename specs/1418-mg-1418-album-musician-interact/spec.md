# Feature Specification: Intended seams, a transitions switch and a user order profile for the album

**Feature Branch**: `platform/macos-arm64` (macOS music lane; spec folder `specs/1418-mg-1418-album-musician-interact`)

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1418 (album, musician: interact; source CAP-0115, source units CX013-0043, CX007-0019, R-IDEA-31117,
CX016-0261; nearest MG-759, MG-756, MG-785, MG-807, MG-760).
AC-1: the intended mark goes in the album relations report (`studio album relations`), read from a plan field, as a
separate "intended" label beside the measured seam; the frozen MG-756 seam values and `studio lab seam-table` output
stay byte-identical; "allowed" describes the plan, not connection quality.
AC-2: a switch turns transition material (fills, risers, pickups at section joins) off; the same plan realised with
and without it differs only in the transition notes. Test `core.arrangement.transitions_toggle` [fail: switching
transitions off also changes non-transition notes].
AC-3: a musician can supply a user order profile file to `studio album sequence`; the command ranks the album orders
under it and every adjacent pair in the chosen order meets the profile's seam bands. Test
`cli.studio.album_sequence_user_profile` [fail: a user profile file is ignored and the frozen catalogue profile is used].
Lane rules (lead, 2026-12-12 15:15 EST): code only in src/generators, src/arrange, src/composer, src/theory and their
tests; the rest is written as a request under "Needs from other lanes" in docs/lab/macos.md. Tests are written and
compiled, never run, and are reported as "written, not run".

## Amendment 2026-12-12 (lead 19:43 EST: done means reachable)

- **AC-1 report label:** `studio album relations` shows `"intended": true` and `"intended_note": "describes the plan,
  not the connection quality"` on a seam whose plan pair is marked. An unmarked seam carries neither key, so reports of
  existing plans keep their bytes; no measured value, band check or outcome changes (lead-reviewable decision: the key
  is written only when true, matching how the plan file writes the mark).
- **AC-2 reachable:** `midigenesis song-from-source SOURCE --plan PLAN.json [--preset ID] [--seed N]
  [--no-transitions] --out FILE` builds the song from an 8-bar source and a JSON section plan (`sections`: label, type,
  bars, energy, roles, carries_source, transition_in); `--no-transitions` is the AC-2 switch. The command did not exist
  before: `arrange::songFromSource` had no caller.
- **AC-3:** `studio album sequence --profile-file FILE` reads a user order profile (`mg.album.order_profile/1`:
  `name` and `bands` with any of `energy_step`, `tempo_ratio`, `key_distance` as [low, high], checked on every adjacent
  pair). The orders are ranked with the profile's breaks weighted above every relation and seam count, so whenever an
  order meets every band the chosen order does. The result names the profile (`sequence.profile` = `user:<name>`) and
  gives `user_profile` with the chosen order's breaks. A bad file is refused with `ws.album.order_profile_file`; giving
  it together with `--order-profile` is refused with `ws.album.order_profile`.

## Clarifications

### Session 2026-12-12

Autonomous run: each answer is the recommended reversible default (no blocking questions, owner rule 2026-12-04),
recorded as a lead-reviewable decision.

- Q: Does the switch also remove the MG-1067 source pickup notes (`pickupTicks`, source notes near the end of bar 8)? → A: No; those are source material, not transition material. Only the fills and pickups the transitions step adds at section joins are left out (FR-002).
- Q: Is the intended mark a flag or free text? → A: A boolean per pair; AC-1 names one meaning, and a label text would be read as a judgement (FR-004).
- Q: What does the build report say for a join the switch left out? → A: One line per join, "section <label>: <kind> left out (transitions off)"; a fill that would have been skipped anyway is reported as skipped only when the switch is on (FR-003, Edge Cases).

## User Scenarios & Testing *(mandatory)*

The users are a musician (or an AI agent acting for one) planning and building an album and its songs, and the
reviewer reading the album reports.

### User Story 1 - Turn transitions off without changing the rest of the song (Priority: P1)

A musician builds a song from an 8-bar source with a section plan that asks for a drum fill and a pickup at two
section joins. They want to hear the song without those transitions, keeping the plan as it is, and compare. Every
other note must stay the same, so the comparison is about the transitions only.

**Why this priority**: it is the only acceptance criterion whose code lies wholly in this lane (AC-2).

**Independent Test**: the MG-1066 hand source and section plan (one fill, one pickup) is realised twice, with the
switch on and off.

**Acceptance Scenarios**:

1. **Given** the plan with one fill and one pickup, **When** it is realised with transitions off, **Then** the song
   equals, note for note and byte for byte as a MIDI file, the same plan realised with every join set to "none".
2. **Given** the same plan, **When** it is realised with transitions on and off, **Then** outside the transition
   windows (the last 4 beats before each planned join) every track has the same notes, the chords are the same, and
   only the on-song has the fill notes in Drums and a Transitions track.
3. **Given** the planted failure (a "switch" that realises the plan with another seed), **When** the same comparison
   is made, **Then** notes outside the windows differ and the test rejects it.
4. **Given** transitions off, **When** the arrangement is diagnosed against the same plan, **Then** no transition
   finding is raised for the joins that were not realised, and the report says the planned transitions were left out.

---

### User Story 2 - Mark a seam as intended in the album plan (Priority: P2)

A musician plans an album where one join between two songs is meant to be abrupt. They mark that pair in the album
relation plan as intended, so the relations report can show "intended" beside the measured seam, without anyone
reading the mark as a statement that the seam is good.

**Why this priority**: AC-1; this lane delivers the plan field, the report is in the analysis and CLI lanes.

**Independent Test**: a relation plan with one pair marked intended is parsed, written and parsed again.

**Acceptance Scenarios**:

1. **Given** a relation plan whose pair 1 has `"intended": true`, **When** it is parsed and written back, **Then** the
   mark survives the round trip and the other pairs have no mark.
2. **Given** any relation plan without the field, **When** it is parsed and written, **Then** the output bytes are
   identical to the output without this feature (the field is written only when true).
3. **Given** a plan whose `intended` is not a boolean, **When** it is parsed, **Then** it is refused with
   `ws.album.relations.schema`.
4. **Given** a plan with a pair marked intended, **When** the plan is validated, **Then** the mark changes no
   validation result: key, tempo and seam bands are checked exactly as before.

### Edge Cases

- A plan with no join set to a transition: the switch changes nothing (both songs are identical).
- A fill that would be skipped anyway (the section before has no unlocked Drums) is not mentioned as left out twice;
  the report lists only joins that the switch left out.
- The switch never changes the chords, the section list, the source tracks or the order of the tracks other than the
  absent Transitions track.
- `intended` on a pair whose relations are all "free" is kept; the mark does not need a band.
- The intended mark does not change the seam values, the seam band checks or the album relation verdicts.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The song-from-source request MUST have a transitions switch, on by default; with it on, every existing
  output stays byte-identical.
- **FR-002**: With the switch off, the build MUST leave out every planned transition (fills in Drums and pickups in the
  Transitions track) and MUST NOT change any other note: the song MUST equal (same MIDI file bytes) the same plan with
  every join set to "none"; only the build report differs, by the lines of FR-003.
- **FR-003**: With the switch off, the report MUST name each join whose planned transition was left out (one line,
  "section <label>: <kind> left out (transitions off)"), and the
  arrangement diagnosis MUST NOT treat those joins as transition windows.
- **FR-004**: The album relation plan MUST accept an optional boolean `intended` per pair (default false), and write it
  only when true, so plans without it keep their bytes.
- **FR-005**: A non-boolean `intended` MUST be refused with `ws.album.relations.schema`; the mark MUST NOT change any
  other validation.
- **FR-006**: The relations report (`studio album relations`) MUST show the mark as a separate `intended` label beside
  each measured seam, read from the plan, and MUST say that it describes the plan, not the connection quality; the
  MG-756 seam values and `studio lab seam-table` output stay byte-identical (analysis and CLI lanes: requested).
- **FR-007**: `studio album sequence` MUST accept a user order profile file, rank the album orders under it and keep
  only orders whose adjacent pairs meet the profile's seam bands (analysis and CLI lanes: requested).
- **FR-008**: Everything here MUST be deterministic and offline; `mg_core` stays Qt- and network-free.

### Key Entities

- **Transitions switch**: on/off flag of a song build; off leaves the planned transitions out.
- **Intended mark**: a per-pair flag in the album relation plan; the musician's statement that this join is meant.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the plan with one fill and one pickup, the off-song and the all-"none" song give the same MIDI file
  bytes (100% of runs).
- **SC-002**: Outside the transition windows, 0 notes differ between the on-song and the off-song.
- **SC-003**: Every existing song-from-source output is unchanged with the switch at its default.
- **SC-004**: A relation plan without the mark is written with exactly the keys it had before (`key`, `seams`, `tempo`
  per pair, no `intended`), and parsing and writing it twice gives the same bytes; a plan with the mark round-trips
  exactly.

## Assumptions

- "Transition material" is what the song-from-source build adds at section joins: fills (in Drums) and pickups (in the
  Transitions track). The build has no riser kind today; a riser added later is transition material by the same rule.
- "The plan" for AC-2 is the song-from-source section plan; for AC-1 it is the album relation plan
  (`mg.album.relations/1`), the plan the relations report already reads.
- The mark is a boolean because AC-1 names one meaning ("allowed by the plan"); the report shows it as the label
  "intended".
- Tests in this lane are written and compiled but not run (owner direction 2026-12-12).

## Dependencies

- MG-1066/MG-1067 song from source (`src/arrange/song_from_source.cpp`): the transitions step.
- MG-759 relation plan (`src/composer/autonomous_album_plan.cpp`): the plan file.
- Analysis and CLI lanes: the `intended` label in the relations report (FR-006), the user profile for
  `studio album sequence` and its test `cli.studio.album_sequence_user_profile` (FR-007), test-audit rows.
