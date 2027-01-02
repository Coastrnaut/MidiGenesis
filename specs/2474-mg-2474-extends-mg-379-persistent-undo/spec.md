# Feature Specification: MG-2474 Extends MG-379 Persistent undo

**Feature Branch**: `feat/spec-ahead-4` (spec directory `2474-mg-2474-extends-mg-379-persistent-undo`)

**Created**: 2026-12-22

**Status**: Draft (spec-ahead: specify..analyze only)

**Input**: User description: "MG-2474 Extends MG-379 Persistent undo (rule-8; R8-201, CX013-0114, CX013-0286). AC-1: the
restart undo test must cover the person's input transaction boundaries (each completed gesture, including several
gestures flushed in one store transaction by the autosave, is exactly one undo step after restart). AC-2: exact-revision
undo is partial evidence; across turns (person, assistant draft, another window) the playable identity of the undone
song (what playback and MIDI export use) must equal the target version's."

**Builds on**: MG-379 (persistent undo, pass), MG-327 (one version per gesture), MG-342 and its "separate undo steps"
amendment (the autosave stores several pending gestures in one store transaction). Rule 8: MG-379 is not reopened.

## Clarifications

### Session 2026-12-22

Autonomous spec-ahead run: recommended documented defaults under the owner's standing instruction (decisions 311 and
323). No owner blocker.

- Q: Is this a test addition or a behaviour change? → A: A test addition only (both ACs are tagged as residual test
  gaps); see Session 2026-12-30.
- Q: What does "restart" mean in the test? → A: Every service, bridge and autosave object is destroyed and the same store
  is reopened, as the MG-379 check does; no process kill (MG-356 covers that).
- Q: Which export defines the playable identity? → A: The product's MIDI export used by the studio's Export (the
  production MIDI writer), plus the fields of the song: tempo and metre map, key changes, and per track
  instrument, channel, mute, solo, controls and notes.

### Session 2026-12-30

Research's sentences of 2026-12-25 and 2026-12-26 (ledger note, group QTM).

- Q: What is the undone song compared with? → A: With (a) the target version and (b) the song the test held in memory before that version was
  stored: exported bytes, tempo and metre map, key changes, and per track instrument, channel, mute, solo, controls and notes.
- Q: May a later gesture of the same flush touch the note that was locked before it? → A: Not in the flushes that are counted. One extra case does:
  the flush is refused, and after a restart none of its gestures is a step.
- Q: Does a gesture that changes nothing count? → A: No. It makes no version and is no step.
- Q: Does this feature change the product? → A: No, it is a test only. A defect that the test finds gets its own id.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - After a restart, each undo takes back exactly one of my gestures (Priority: P1)

The musician makes several edits quickly (a note drag, a velocity change, a deletion); the autosave stores them
together. The studio is closed or stops. After reopening, each press of Undo takes back exactly one of those gestures,
newest first, never half a gesture and never two at once. Redo brings them back one at a time.

**Why this priority**: MG-379's restart test undoes single edits only; the grouping the autosave does is where a
boundary could be lost.

**Independent Test**: Queue three gestures, flush them in one store transaction, restart, then undo three times; after
each undo the song equals the state before the matching gesture. Planted fault: a flush that stores the three gestures
as one version (boundaries lost) fails.

**Acceptance Scenarios**:

1. **Given** three gestures stored in one transaction, **When** the workspace is reopened and Undo pressed once,
   **Then** only the third gesture is taken back.
2. **Given** the same, **When** Undo is pressed three times and Redo three times, **Then** each step matches one
   gesture and the song ends equal to the state after the third gesture.
3. **Given** a gesture that changes a lock and one that edits notes in the same flush, **When** undone after restart,
   **Then** each is its own step with its own kind.

---

### User Story 2 - Undo gives me back what I heard, not only the same version number (Priority: P1)

The person edits, an assistant then works on a draft branch, another window changes the main branch, and the person
undoes on main. What plays and what is exported after the undo is identical to the target version: same notes, tempo
and meter, instruments and channels, so the exported MIDI file has the same bytes. Matching the target's content id
alone is not accepted as proof.

**Why this priority**: Undo restores stored content, but the playable song also depends on things read with it; the
check must cover what the person hears.

**Independent Test**: Build a history across turns, undo to a target, export the playable MIDI of the undone head and
of the target version, compare bytes and the playable fields. Planted fault: an undo that restores the score but keeps
the later tempo (or instrument) fails even though the score part matches.

**Acceptance Scenarios**:

1. **Given** edits by the person, an assistant draft and another window, **When** the person undoes to a target,
   **Then** the playable identity of the new head equals the target's.
2. **Given** a planted undo whose tempo differs from the target, **When** compared, **Then** the test fails.

### Edge Cases

- Undo of the whole flush followed by a new gesture: redo is cleared as in MG-379.
- A flush interrupted by a stop before its transaction committed: none of its gestures exist after restart (the
  transaction is all or nothing); undo continues from the previous gesture.
- An assistant's draft branch is never changed by undo on main.
- A flush in which a later gesture touches the note that an earlier one locked: refused as a whole; none of its gestures is a step after a restart.
- A gesture that changes nothing, inside a flush: no version, no step.
- A flush refused because another window committed first (stale version): no gesture of that flush becomes an undo
  step; the autosave shows the head as MG-342/MG-547 define, and undo continues from the stored history.
- Workspaces stored before this feature replay unchanged; nothing new is stored.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: After a restart, each gesture stored by the autosave, including several in one transaction, MUST be
  exactly one undo step and one redo step, in gesture order, whether the autosave stores at once (flush) or in the
  background (the asynchronous store).
- **FR-002**: After each undo the song MUST equal the state before the matching gesture (notes, locks, plan state).
- **FR-003**: The undone head's playable identity MUST equal the target version's: the exported MIDI file bytes, tempo and
  metre map, key changes, and per track instrument, channel, mute, solo, controls and notes. The same MUST hold against the song that
  the test held in memory before that version was stored.
- **FR-004**: The playable comparison MUST be made by code separate from the undo path (export of both versions, not
  a reuse of the restored content id).
- **FR-005**: The checks MUST cover changes from at least three actors (the person, an assistant's draft, another
  window on the same branch).
- **FR-006**: Each acceptance test MUST include a planted case it rejects (boundaries merged; playable field differing
  under an equal score).
- **FR-007**: No stored field or schema changes; stored workspaces replay unchanged; tests contact no provider.
- **FR-008**: The studio's mapping of mouse and keyboard input to gestures (src/gui) is a split for the studio window
  slot; this feature covers the Qt-free gesture path the studio calls.

### Key Entities

- **Gesture**: one completed change by the person, stored as one version.
- **Flush**: one store transaction holding several gestures in order.
- **Playable identity**: the exported MIDI file bytes and the playback fields of a version.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For flushes of 1, 3 and 10 gestures, the number of undo steps after restart equals the number of gestures.
- **SC-002**: 100% of undone heads in the tests have byte-identical exported MIDI to their targets.
- **SC-003**: Both planted cases are rejected; existing MG-379 checks pass unchanged.

## Assumptions

- "Another window" is a second service on the same store, as the MG-379 checks already use.
- Assistant turns write only to draft branches (Studio 2.0 rule); their effect on main is through the person's merge
  or approval, which is a version like any other.

## Notes

- Size: about 2 h; no split needed. GUI split: studio window slot (input-to-gesture mapping test with the piano roll).
