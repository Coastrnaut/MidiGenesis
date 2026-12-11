# Feature Specification: Repair inside protected scope refused

**Feature Branch**: `round8/mg-1054-1058-findings` (group G13; spec folder
`specs/1057-mg-1057-repair-inside-protected-scope-refused`)

**Created**: 2026-12-09

**Status**: Draft

**Input**: MG-1057 (Round 8, handle F13-c, group G13, wave 3). Plan entry "MG-1057 — F13-c" in
`docs/lab/engineering/rounds/round8/round8-plan.md`; master plan §R8F13 ("optional minimal repair preview/undo
through F14", exit "safe locked repair refusal") and §6 R8F21-AC04. Predecessor MG-1054 (finding and location);
uses the MG-1055 repair preview. Draft predecessor MG-1059 (scoped regeneration, later id) is not a dependency; undo
(R8F21-AC05, shared with R8F14-AC04) stays with F14.

## Clarifications

### Session 2026-12-09

Autonomous run: each answer is the recommended reversible default (no blocking questions).

- Q: What exactly is the "canonical hash" of a song? → A: The SHA-256 (lower-case hex) of the song's existing
  deterministic JSON serialisation dumped compactly; the same function is used before and after so equality is exact.
- Q: Does a lock refusal happen before or after the repaired copy is built? → A: The copy is built first (in memory
  only), then checked; on refusal the copy is discarded and only the refusal is returned, so the check uses the same
  rule as every versioned change.
- Q: May a repair exempt a lock that the person has already agreed to release? → A: No. This feature never takes an
  exemption list; releasing a lock is the person's separate action, after which a new request is made.
- Q: How is the "scope change" offered? → A: As data on the refusal: the violated lock keys (for example
  `region:rl1`, `note:17`, `track:3`) and a one-line text naming the lock to release or the note to exclude; no
  dialog, no automatic retry.
- Q: Which fields may the hanging-note repair change? → A: Only the note's duration; start, pitch, velocity, id and
  every other note, chord, control and section stay identical, which the scope check verifies field by field.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A repair never touches protected material (Priority: P1)

The inspector reports a hanging note (or an out-of-range bass note) that lies inside a locked region, on a locked
track or is itself locked. The person asks for the suggested repair. The system refuses and says which lock protects
it, and offers the scope change the person would need to make; the song stays exactly as it was (R8F21-AC04).

**Why this priority**: locks are the person's promise that material will not change; a repair path that bypasses them
would break every lock guarantee the workspace gives.

**Independent Test**: a song with a hanging note inside a region lock; request the repair; check the refusal code,
the named lock and that the song's canonical hash is unchanged.

**Acceptance Scenarios**:

1. **Given** a hanging-note finding whose note is inside region lock `rl1`, **When** the repair is requested, **Then**
   it is refused with `repair.locked`, the result names `region:rl1` and asks for a scope change ("unlock rl1 or
   exclude this note"), and the song hash before and after is identical.
2. **Given** the note itself is locked, or its track is locked, **Then** the refusal names `note:<id>` or
   `track:<id>` respectively, with the same unchanged hash.
3. **Given** the same finding with no lock covering the note, **When** the repair is requested, **Then** a repaired
   copy is returned in which only that note's end changed (exactly as in the preview), and the input song is still
   unchanged (the caller decides whether to commit it).

---

### User Story 2 - A repair that edits outside its finding is caught (Priority: P1)

A repair (from a buggy or hostile repair producer) changes something beyond the finding's location, for example a
note one tick outside the span or on another track.

**Acceptance Scenarios**:

1. **Given** a proposed repaired song that also moves an unrelated note by one tick, **When** it is checked against
   the finding, **Then** it is refused with `repair.outside_scope` naming the extra changed note, and the original is
   unchanged (negative: planted outside edit caught).
2. **Given** a proposed repaired song that changes only the finding's notes, **Then** the check accepts it.

### Edge Cases

- Finding with no note ids (song-wide or track-and-tick only): repair refused with `repair.no_target`.
- Finding without a repair preview: `repair.unavailable`.
- Stored region locks unreadable (malformed): refused, fail closed (`repair.locked` naming `region:malformed`).
- Repair that would produce an identical song: `repair.no_change`.
- Chord locks: a repair that changes chords inside a chord-locked region is refused like notes.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The shell (studio-facing, Qt-free) library MUST offer a repair request for one finding that carries a repair preview: it
  builds the repaired copy from the preview and returns either the repaired copy or a refusal; the input song is never
  modified.
- **FR-002**: Before returning a repaired copy, the request MUST check the copy against the original with the
  workspace's existing lock rules (note, track, chord and region locks, the same rules every versioned change uses);
  any violation refuses with `repair.locked`, lists the violated lock keys and states the scope change needed
  (`scope_change`: the lock keys to release or the notes to exclude).
- **FR-003**: The request MUST check that every difference between the original and the copy lies inside the
  finding's scope (its note ids; for a note, only that note's fields named by the preview may change); otherwise it
  refuses with `repair.outside_scope`, naming the first differing item. The same check is offered for a caller-made
  copy (scope check of an arbitrary proposed song against a finding).
- **FR-004**: Refusal codes: `repair.locked`, `repair.outside_scope`, `repair.no_target`, `repair.unavailable`,
  `repair.no_change`; each refusal carries the original's canonical hash so callers can show it is unchanged. The
  conditions are tested in this order: finding without a repair preview (`repair.unavailable`), preview target note
  not in the song (`repair.no_target`), copy built, copy equal to the original (`repair.no_change`), lock violations
  (`repair.locked`), differences outside scope (`repair.outside_scope`). The canonical hash is the lowercase sha256
  hex of the song's compact JSON serialisation.
- **FR-005**: The result of a successful repair carries the original hash, the repaired hash and a one-line diff text
  ("note 17: end 3840 -> 1440"); committing it (one undo step through the studio document) is the caller's choice and
  outside this feature.
- **FR-006**: The request is deterministic, offline and Qt-free.

### Key Entities

- **Repair request**: song, finding (with location and repair preview).
- **Repair result**: status (repaired or refused), code, violated locks, scope change, original hash, repaired hash,
  diff text, repaired song when accepted.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100% of locked fixtures (region, note, track, chord, malformed) the repair is refused and the
  original's canonical hash is identical before and after.
- **SC-002**: The planted one-tick outside edit and the other-track edit are refused in 2 of 2 cases; the in-scope
  repair is accepted in 1 of 1.
- **SC-004 (evidence)**: SC-001..SC-003 are shown by the CTest `core.findings_repair`
  (tests/core_standalone/findings_repair_check.cpp, log line `findings_repair_check: OK`).
- **SC-003**: An unlocked repair changes exactly the one field the preview names (independent event diff shows one
  change).

## Assumptions

- The canonical hash is the SHA-256 of the existing deterministic song JSON serialisation (compact dump).
- Only repairs that have a preview (MG-1055 hanging note; MG-1054 out-of-range octave move when added later) are
  requestable; other findings report `repair.unavailable`.
- Asking for a scope change means returning the needed change to the caller; locks are changed only by the person
  through the existing lock commands.
