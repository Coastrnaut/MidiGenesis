# Feature Specification: Overlapping role tasks are refused before any paid call, on every route (MG-4768)

**Feature Branch**: `feat/mg-4766-4768-unwired`

**Created**: 2026-12-25

**Status**: Draft

**Input**: User description: "Two role tasks that may write the same bars of the same part are refused before any paid call, on every route that
runs roles side by side: the shared parallel batch, the full-song workflow (all stages checked before the first call of the song) and the
concurrent realisation. Today the check runs only on the scheduled route. No overlapping pair is known in shipped plans; shipped plans must not
start being refused, and a window whose only overlap is a ringing tail runs later instead of being refused."

## Background

When several roles write a song side by side, each task says which part and which bars it may write. If two tasks may write the same bars of
the same part, one of the two answers is thrown away or held back as a conflict, after both were paid for. MG-1259 (passed) promises that such
a pair is refused before any call. Its check runs only on a route that nothing in the product uses; composing a whole song goes round it.

One route is outside this feature: the composer session lets its analysis roles read the song side by side. They work offline and write
nothing, and its writing roles run one after the other, so no pair can arise there.

No plan of the product is known to have such a pair, so this is a missing guard and not a proven double charge.

## Clarifications

### Session 2026-12-25 (autonomous defaults, recorded as reversible decisions)

- Q: Is a pair refused or run one after the other? → A: Refused when both name the same bars as their own, because one answer would be paid for
  and lost. Run one after the other when only a ringing note reaches into the next window (FR-001, FR-004).
- Q: When is a whole song checked? → A: Once, over all stages, before anything is stored, so that no stage has been paid for (FR-002).
- Q: Do two tasks of different stages for the same bars of a part count in a whole song? → A: Yes; the later would write over the paid work of
  the earlier (FR-002).
- Q: May a caller switch the check off? → A: Only a test inside the program (FR-006).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A whole song with overlapping tasks costs nothing (Priority: P1)

A person starts a composition with an AI service. If the plan of the song gives the same bars of a part to two tasks, the composition ends
before the first request, and the answer names both tasks, the part and the bars.

**Why this priority**: This route is the one a person pays for.

**Independent Test**: Plant an overlapping pair in the last stage of a song's plan and count the requests.

**Acceptance Scenarios**:

1. **Given** a plan whose last stage has two tasks for bars 5-8 of the same part, **When** the composition starts with a counting stand-in for
   the service, **Then** it is refused with `orch.schedule.overlap`, the message names both tasks, the part and the bars, 0 requests were made
   and no draft was stored.
2. **Given** a plan with two tasks of different stages for the same bars of the same part, **When** the composition starts, **Then** it is refused
   the same way before the first stage.
3. **Given** an ordinary song, **When** the composition runs, **Then** its result is the same as before this feature.

### User Story 2 - No route goes round the check (Priority: P1)

A person realises a plan, or runs roles side by side in a way that is added later. Such a run is checked first, as a whole song is.

**Why this priority**: A check that one way goes round protects nobody; that is how the promise of MG-1259 was lost.

**Independent Test**: Plant an overlapping pair on each route and count the calls of the task functions.

**Acceptance Scenarios**:

1. **Given** two tasks that may write the same bars of the same part, **When** they are run side by side without a schedule, **Then** the run is
   refused with `orch.schedule.overlap` before any task starts.
2. **Given** a plan whose parts are realised side by side and two of these tasks may write the same part, **When** it runs, **Then** it is refused
   the same way with 0 calls.
3. **Given** a task that only reads and one that writes the same bars, **When** they run side by side, **Then** they are not refused.
4. **Given** a single task whose bars start below 1, or end before they start, **When** it is run, **Then** it is refused with
   `orch.schedule.scope` before it starts.

### User Story 3 - Songs that work today keep working (Priority: P1)

A person composes a song in a style or from a plan that works today, and gets the same song as before.

**Why this priority**: No shipped plan is known to have an overlap, so a false refusal would do more harm than the missing check.

**Independent Test**: Compose songs of many styles, forms and seeds without a service, and compare them with the check switched off.

**Acceptance Scenarios**:

1. **Given** the shipped styles and example plans, **When** each is composed offline, **Then** none is refused for an overlap.
2. **Given** two windows of the same part whose own bars differ, where the last note of the first rings into the second, **When** the song is
   composed, **Then** the second window runs after the first instead of beside it, and the song is not refused.

### Edge Cases

- A task without a part, or for the whole song, counts as every part or every bar.
- Two tasks for different parts in the same bars, or for the same part in different bars, are not an overlap.
- The same key twice, an unknown key or a dependent pair keep today's refusals, which come first.
- A single task never overlaps.
- A result that writes outside its declared bars is still held back as today.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every run of role tasks side by side that may write MUST refuse, before any task starts, two writing tasks whose parts and bars intersect, with
  `orch.schedule.overlap` and a message that names both roles and tasks, the shared parts and the bars (for two
  tasks of the whole song: bar 1 to the song's last bar). Every such run,
  also one added later, MUST be checked.
- **FR-002**: The whole-song composition MUST check the bars of all its tasks, over all stages together, before it stores a draft or makes a
  request. Bars that a note only rings into are not a window's own bars.
- **FR-003**: Tasks that only read MUST NOT count.
- **FR-004**: Two windows of one part whose own bars differ and whose declared bars meet only because a note rings on MUST run one after the
  other and MUST NOT be refused. A song without such windows MUST be composed exactly as before. Only the whole-song composition
  separates such windows; any other run refuses declared bars that meet.
- **FR-005**: The refusals that exist today MUST keep their codes and their order before the new one. A task whose bars start
  below 1 or end before they start is refused with `orch.schedule.scope`, also when it is the only one.
- **FR-006**: No person and no caller of the program MUST be able to switch the check off. Only the program's own tests may.

### Key Entities

- **Role task**: a role, the parts and bars it may write, and whether it writes or only reads.
- **Window**: a role task of the whole-song composition: one part, a range of bars of its own, and the bar its last note rings into.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On each of the 3 routes (tasks side by side, whole song, realisation of a plan) a planted overlapping pair gives the refusal and 0
  calls.
- **SC-002**: 0 of these is refused for an overlap: every style in the program's list of styles, the example plan `examples/morning_canon.mgl`,
  and the test plan `tests/workspace/fixtures/concurrent_realisation_plan.mgl`.
- **SC-003**: The existing checks `core.full_song_standalone` and `core.concurrent_realisation` stay green, and no value that they expect is
  changed for this feature.
- **SC-004**: With the check removed, the test of each route fails.

## Assumptions

- The guard is not evidence of an earlier double charge; none is known.
- MG-1259's folder stays as it is; its scheduled route keeps its own check and its order of refusals.
- A plan text can't cause a pair in the realisation: two parts of one name are already refused as an error of the plan. The check guards the
  route against a later change of the program.
- The realisation makes a second run with one task for the whole song. A run with one task can't have a pair, so nothing is planted there.
- The realisation of a plan has no command or window today. It runs offline only and is covered because it is one of the routes.
