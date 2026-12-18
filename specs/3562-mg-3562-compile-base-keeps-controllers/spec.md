# Feature Specification: Compiling over a song names every controller it leaves out

**Feature Branch**: `feat/mg-3562-3564-merge`

**Created**: 2026-12-18

**Status**: Draft

**Input**: MG-3562. Finding from the MG-3558 read: `mgl compile PLAN --base SONG` silently drops the controllers, bends, pressure and program changes of every track that is not locked itself. Acceptance: compile --base keeps every controller of unlocked tracks, or names each one it drops, with one planted case.

## What happens today

Read from the code at 73240b667.

`mgl compile PLAN --base SONG` writes the song anew from the plan. It keeps a locked track as it is and the locked notes of other tracks. Every other track gets only the controller events that the plan itself writes: the controller curves of its sections and the events of its `PATCH` directives. Volume, pan, pedal, bends, pressure and program changes that the song had on such a track are gone, also when nothing in the song is locked. The command prints no word about it.

The same compile runs behind other doors: the studio's plan editor, the MCP tool `mgl.compile_candidate`, the plan check of the editor and the specialists' dry run. The lock rule of MG-3558 relies on the present behaviour ("compiling a plan keeps none but those that a PATCH in the plan writes").

## Clarifications

### Session 2026-12-18

Answered with documented, reversible defaults (autonomous run; recorded as lead-decision defaults in the commit).

- Q: Keep the controllers, or name the ones that go? → A: Name them. A plan is the whole description of the unlocked tracks; keeping the song's controllers would mix two descriptions (a plan's curve and the old events in the same bars), change the songs that every compile-over-a-song path writes today, and contradict the lock rule's advice of MG-3558. Naming changes no song and tells the person exactly what to write in the plan, or what to lock.
- Q: What is "each one"? → A: Each controller of each track: one controller number (for example controller 7), pitch bend, channel pressure, pressure on one key, or program change. For each the count of events that go and the bars they were in. Single events are not listed one by one: a bend curve has hundreds.
- Q: Which events count as dropped? → A: An event of the base song on a track that the compiled song also has (same name) and that is not locked, which is not in the compiled track (same tick, kind, number and value). An event that the plan writes again exactly is kept, not dropped.
- Q: And a track of the base that the plan leaves out? → A: Out of scope: such a track goes with all its notes; that is the plan's choice, and the existing lock check already refuses it when it holds locked material.
- Q: Is it a warning or an error? → A: A warning. The compile still succeeds and writes its file; only the text is new.
- Q: In which order are tracks and controllers named? → A: Tracks in the order of the compiled song; within a track: program change, controller numbers ascending, pitch bend, channel pressure, then pressure on keys by key ascending. Equal inputs give equal text.
- Q: What if the lock check of MG-3558 then refuses the compile? → A: The refusal stands and nothing is written; the warning is printed with the other diagnostics of the compile before it, as today.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The person learns which controllers a compile leaves out (Priority: P1)

A musician has a song with a volume setting and a sustain pedal on the piano, and compiles a revised plan over it.

**Why this priority**: today the mix of the song is lost without a word; this is the whole finding.

**Independent Test**: one planted song with controllers on an unlocked track and one plan without them; compile with the base.

**Acceptance Scenarios**:

1. **Given** a song whose unlocked track "Keys" has controller 7 in bar 1 and controller 64 in bars 2-3, **When** a plan with track Keys and no controller is compiled over it, **Then** the compile succeeds and gives one warning for Keys that names controller 7 (1 event, bar 1) and controller 64 (its count, bars 2-3), and how to keep them.
2. **Given** the same song, **When** the plan writes the controller 7 event again exactly with a `PATCH`, **Then** controller 7 is no longer named; controller 64 still is.
3. **Given** a song whose track with controllers is locked, **When** the plan is compiled over it, **Then** no such warning is given: the locked track is kept with its controllers.
4. **Given** a song without any controller event, **When** a plan is compiled over it, **Then** no such warning is given.

### User Story 2 - Every door says the same (Priority: P2)

The same warning appears wherever a plan is compiled over a song (command line, studio editor, MCP tool), because it comes from the compile itself.

**Independent Test**: the planted case through the command line prints the warning.

**Acceptance Scenarios**:

1. **Given** the planted song and plan, **When** `mgl compile PLAN --base SONG --out OUT` runs, **Then** the warning is printed and OUT is written with the same bytes as before this feature.

### Edge Cases

- A base track with program changes only: the program change is named.
- Pressure on single keys: each key counts as its own controller ("pressure on key 60").
- Events in a bar that no longer exists after the plan's sections: the bar is still counted from the base song's time map.
- A compile without a base: nothing changes.
- A compile that fails: no warning is added beyond its errors.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A compile over a base song MUST give one warning per kept, unlocked track whose base controller events are not all in the compiled track.
- **FR-002**: The warning MUST name each controller that loses events (controller number, pitch bend, channel pressure, pressure on a key, program change) with the number of events that go and the first and last bar (counted from 1) they were in.
- **FR-003**: The warning MUST say how to keep them: write them with a `PATCH` in the plan, set the track's instrument in the plan, or lock the track.
- **FR-004**: An event that the compiled track has with the same tick, kind, number and value MUST NOT be counted as dropped.
- **FR-005**: Locked tracks, tracks the plan leaves out and compiles without a base MUST NOT give this warning.
- **FR-006**: The compiled song MUST stay exactly as before this feature (same events, same bytes when written).
- **FR-008**: Tracks MUST be named in the order of the compiled song and, within a track, controllers in a fixed order (program change, controller numbers ascending, pitch bend, channel pressure, pressure on keys ascending), so equal inputs give equal text.
- **FR-007**: The warning code MUST be `mgl.compile.base_controllers_dropped`, so callers and tests can find it.

### Key Entities

- **Dropped controller**: per track and controller, the count of base events that are not in the compiled track and the bars they were in.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the planted case, 100% of the controllers that lose events are named, with the correct counts and bars.
- **SC-002**: In the planted case, 0 controllers are named that the compiled song still has.
- **SC-003**: The compiled MIDI file of the planted case has the same bytes with and without this feature.

## Assumptions

- The person reads warnings of the command (they are printed today for other compile warnings).
- Chart compiles and the Music lane do not compile over a base song, so chart MIDI bytes and Music-lane numbers do not move (checked: no chart command passes a base to the compile).

## Limits

- Controllers are not kept; that would be a separate feature with its own rule for a plan's curves over old events.
- Tracks that the plan leaves out are not named here.
