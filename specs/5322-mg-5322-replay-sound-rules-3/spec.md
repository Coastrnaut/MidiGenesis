# Feature Specification: A song made with sound rules 3 replays under rules 3

**Feature Branch**: `feat/g17-replay-velocity`

**Created**: 2026-12-29

**Status**: Draft

**Input**: MG-5322: "A song made with sound rules 3 replays under rules 3, not as a false 'differs'." Acceptance: AC-1 a
rules-3 version replays as the same in `studio song replay` and `check-archive`; AC-2 rules 1 and 2 replay unchanged.

## Background

A song made from a plan keeps the plan. `studio song replay` and `midigenesis_ws check-archive` make every kept plan again
and say whether the notes are the same. For that they must compile the plan with the settings it was made with. One of them
is the number of the *sound rules* (`--sound-rules 1|2|3`):

- 1: the notes of the earliest builds.
- 2: the usual setting. An arpeggio without a chord plays the third of the song's own scale.
- 3: rules 2, and a section that states an ENERGY keeps that loudness, whatever its TENSION is (MG-3833).

The song stores a mark, `mgl.sound_rules`, only when rule 2 or 3 was at work: "2" or "3". Without a mark the notes of rules 1
are right.

**The fault**: the replay takes every mark for rules 2. A song marked "3" is made again with rules 2, gets other loudness,
and is reported as `differs` although nothing changed. A real change then looks like this false alarm, and
`first_difference` can name the wrong version. Nothing is written and no note is lost. `studio reproduce` reads the mark
correctly.

## Clarifications

### Session 2026-12-29

- Q: What happens with a mark this build does not know, for example "4" from a later build? → A: As today: rules 2. No new
  message (the scope is the false report for "3").
- Q: Should the mark be read in one place for `studio reproduce` and the replay of a history? → A: Yes. The two readers
  differed, and that was the cause.
- Q: Does the stored mark, the replay report or its schema change? → A: No.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A song made with rules 3 is said to be the same (Priority: P1)

A person made a song with sound rules 3 and asks whether its history can be made again, in the open song or from its archive.

**Why this priority**: this is the fault. A report that cries wolf is not read.

**Independent Test**: make a song from a plan with an ENERGY and a TENSION in one section under rules 3, replay it, and
archive it and check the archive.

**Acceptance Scenarios**:

1. **Given** a version made with rules 3 whose mark is "3", **When** `studio song replay` runs, **Then** the version is
   `reproduced`, the outcome is `reproduced` and `first_difference` is empty.
2. **Given** an archive of that song, **When** `check-archive` runs, **Then** its replay counts one version as `reproduced`,
   none as `differs`, and `first_difference` is empty.

---

### User Story 2 - A real change is still named, at the right version (Priority: P1)

**Why this priority**: a replay that no longer sees a change would be worse than the false alarm.

**Independent Test**: a history of three versions made with rules 3, with one note of the second one changed while its plan
is kept.

**Acceptance Scenarios**:

1. **Given** that history, **When** it is replayed, **Then** exactly one version is `differs`, `first_difference` names the
   second version, and the shown event is the changed note.
2. **Given** an archive whose rules-3 version has a changed note, **When** the archive is checked, **Then** the replay counts
   one `differs` and `first_difference` names that version.

---

### User Story 3 - Rules 1 and 2 are untouched (Priority: P1)

**Why this priority**: nearly every existing song has no mark or the mark "2".

**Independent Test**: one plan in which rule 2 matters, stored once with rules 1 and once with rules 2.

**Acceptance Scenarios**:

1. **Given** a version made with rules 2 whose mark is "2", **When** it is replayed, **Then** it is `reproduced`.
2. **Given** a version of the same plan made with rules 1 and so without a mark, **When** it is replayed, **Then** it is
   `reproduced`, although rules 2 would give other notes.

### Edge Cases

- A plan compiled with rules 3 in which rule 3 changed nothing has the mark "2" or none, and replays under that.
- One history with versions of all three rules: each one is made again under its own mark.
- An unknown or damaged mark: rules 2, as today.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The replay of a kept version MUST use the sound rules its mark names: "3" gives 3, any other mark gives 2, no
  mark gives 1.
- **FR-002**: `studio song replay` and `midigenesis_ws check-archive` MUST report an unchanged version made with rules 3 as
  `reproduced`.
- **FR-003**: A version made with rules 3 whose notes differ from its kept plan MUST be reported as `differs`, and
  `first_difference` MUST name the earliest such version and its first differing event.
- **FR-004**: Versions made with rules 1 or 2 MUST replay as before.
- **FR-005**: `studio reproduce` and the replay of a history MUST take the rules from the same reading of the mark.
- **FR-006**: No stored song, stored hash, golden song or report field may change. The replay writes nothing.

### Key Entities

- **Sound rules mark**: the song's stored note `mgl.sound_rules`, "2" or "3", present only when that rule changed something.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A song with one version per sound rule replays with three `reproduced` and no `differs`.
- **SC-002**: In a history of three rules-3 versions with one changed note, exactly one version differs and it is the right one.
- **SC-003**: The archive check of a rules-3 song counts it as `reproduced`; with one changed note it counts one `differs`.
- **SC-004**: The tests that hold the checks of SC-001, SC-002 and SC-003 are red on the commit that adds them (e2a8cf23ed) and green
  at the tip of the branch.

## Assumptions

- Offline and local: no provider, no network, no spend, no privacy change. Tests use made-up songs only.
- Rules 3 is chosen only by name (`--sound-rules 3`); the usual setting stays 2.
- Evidence: the logs of the tests named in tasks.md, from the gate that records the feature.
- Out of scope: the texts of `studio reproduce`, and which rules a new compile of an old song uses.
