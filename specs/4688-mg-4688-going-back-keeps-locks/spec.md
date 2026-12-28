# Feature Specification: Restore, undo and redo never change locked material

**Feature Branch**: `spec/high-4670-4688` (ledger id MG-4688, spec folder `specs/4688-mg-4688-going-back-keeps-locks`)

**Created**: 2026-12-24

**Status**: Draft

**Input**: MG-4688 (reserve; LOST WORK HIGH, audit d451-060 of MG-391). Allocation note:
`C:/GIT/MidiGenesis-tmp/alloc-after-q.md`, 23:17 entry.

## Background (facts at 3fc1a5524d)

- MG-391's clarification says a lock bypass is "any change to locked material ... by anything but the person's
  explicit lock change", including "restores of unlocked content over locked material", which "are all refused or
  surface as conflicts" (`specs/391-mg-391-history-integration/spec.md:30-32`, scenario `:74-75`).
- The service treats restore, undo and redo as "going back" (`src/workspace/service.cpp:627-630`). Going back may change
  the lock summary (`:643`; `src/workspace/lock_rule.cpp:117`). Every lock the target version does not have is then
  exempt from the locked-material check (`lock_rule.cpp:123`, `LockDelta::exempt` at `:95-100`), and the "heard as
  before" check is skipped (`lock_rule.cpp:144`).
- Result: when the version gone back to does not lock a note, track, chord or section that is locked now, going back
  removes the lock and changes or deletes that material in one step. Example (restore): r1 note N = A unlocked; r2 N = B;
  r3 lock N. Restoring r1 sets N = A and unlocks it. Example (stale undo): r1 N = B unlocked; r2 the person restores r0
  where N = A is locked. Undo of r2 goes back to r1 and silently changes the locked N from A to B.
- MG-1226 FR-007 (`specs/1226-mg-1226-lock-override-records-the-real-actor/spec.md:119-121`) accepts such a combined
  "clear and change" from "a person in the studio, or a command line with the override", and its test asserts that the
  studio person's restore changes the locked pitch (`tests/core_standalone/workspace_lock_override_actor_check.cpp:168-173`).
  This conflicts with MG-391; see Clarifications.
- The history-integration gate run checks only the one note on main and only while it exists
  (`tests/core_standalone/workspace_history_integration_check.cpp:443-445`). Its random restore may reach the empty first
  version (`:361`), which deletes the locked note without failing the run.
- The studio shows an undo or redo refusal as "Nothing was undone: <reason>." / "Nothing was redone: <reason>."
  (`src/gui/document.cpp:784-787`).

## Clarifications

### Session 2026-12-24

Autonomous run: each question is answered with a documented default (lead decision, reversible).

- Q: MG-391 refuses going back over locked material; MG-1226 FR-007 accepts it from a person in the studio or a
  command line with `--allow-lock-override`. Which wins? → A: For the studio person (an interactive caller with no
  override), MG-391 wins: going back that would change material locked at the head is refused with
  `ws.service.locked`. This id supersedes MG-1226 FR-007 for that caller (cycle-time rule 8: a change to a passed
  feature becomes a new id); the test lines named above change with it. A command line with the explicit override
  keeps MG-1226 FR-007 and FR-008, because the override is the person's explicit decision to clear a lock and is recorded
  as the version's author. Open decision for the owner: also refuse with the override.
- Q: May going back still change lock marks? → A: Yes. Going back may add or remove locks as long as the content of
  everything locked at the head stays the same. So undo and redo of a plain lock change, and a restore that only adds
  locks, keep working.
- Q: What counts as "changing locked material"? → A: The same test the service uses for a lock change: a locked note,
  chord, track or section at the head is changed, moved or deleted (after taking the head's lock marks over the target).
  Mute, solo and group of a locked track stay the person's to change (MG-3938 listening aids).
- Q: Is the "heard as before" check for locked bars added for going back? → A: No. MG-3561 left it out on purpose; this
  id adds only the content check. Open decision for the owner.
- Q: Where do the new tests live? → A: A new Qt-free check `core.workspace_lock_going_back` for FR-001..FR-004 and
  FR-006, the existing `core.workspace_lock_override_actor` for FR-005 (its studio-person line flips), and the existing
  `core.workspace_history_integration_standalone` for FR-007. The studio refusal wording goes through the existing
  undo refusal signal; no new studio test is needed beyond checking the reason text reaches it.
- Q: Does undo to the empty first version of a song that has a locked note count? → A: Yes: the locked note would be
  deleted, so it is refused. The history gate's random restore therefore counts that case as a lock refusal.
- Q: Does a refused undo or redo change the undo stack? → A: No: nothing is written; the next undo offers the same
  target again and is refused again until the person unlocks or restores another version.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Restoring an old version keeps what the person locked (Priority: P1)

A person locks a note they like, then restores an older version from history in which that note was different and
unlocked. The restore is refused, the locked note is unchanged, and the person is told which material is locked and
that they can unlock it first.

**Why this priority**: the locked note is the person's protected work; losing it silently is the reported fault.

**Independent Test**: on an in-memory workspace, r1 N = A, r2 N = B, r3 lock N; restore r1 as the person →
`ws.service.locked`, head still r3, N = B and locked.

**Acceptance Scenarios**:

1. **Given** r1 (N = A, unlocked), r2 (N = B), r3 (N locked), **When** the person restores r1, **Then** the restore is
   refused with `ws.service.locked`, no version is added, and N is B and locked.
2. **Given** the same history, **When** the person unlocks N (r4) and then restores r1, **Then** the restore is stored
   and N = A.
3. **Given** a version that differs from the head only in unlocked material and in extra locks, **When** the person
   restores it, **Then** it is stored as today.

---

### User Story 2 - Undo and redo never cross a lock (Priority: P1)

A person's undo or redo whose target was recorded before a lock was set is refused when it would change the locked
material, and says so. Undo and redo of a lock change itself still work.

**Why this priority**: undo is the most common way back; a stale undo entry must not reach locked material.

**Independent Test** (histories step by step, outside review 2026-12-25):

- Stale undo: r0 N = A, locked. r1 the person unlocks N. r2 the person sets N = B. r3 the person restores r0 (N = A,
  locked again; stored, since nothing locked at r2 changes). Undo (target r2: N = B, unlocked) → refused
  `ws.service.locked`.
- Stale redo: r1 N = B, unlocked. r2 the person sets N = A. r3 the person locks N. r4 a command line with the override
  restores r1 (N = B, unlocked; stored with author `script:lock-override`, MG-1226). The person undoes r4 (target r3:
  N = A, locked; stored, since nothing is locked at r4). Redo (target r4: N = B, unlocked) → refused `ws.service.locked`.

**Acceptance Scenarios**:

1. **Given** the stale-undo history above, **When** the person presses Undo, **Then** it is refused with
   `ws.service.locked`, the head and the undo stack are unchanged, and the studio says "Nothing was undone: ..."
   naming the locked material.
2. **Given** the stale-redo history above, **When** the person presses Redo, **Then** it is refused the same way and
   the studio says "Nothing was redone: ...".
3. **Given** r2 (edit) and r3 (lock N only), **When** the person undoes r3 and redoes it, **Then** both are stored (lock
   marks change, content unchanged).

---

### User Story 3 - The history gate catches any lock bypass on the way back (Priority: P2)

The seeded history-integration run checks after every step that no material locked before the step changed unless
the step was the person's explicit unlock (or a command line with the override), and counts going-back refusals.

**Why this priority**: the gate missed this fault because it checked one note only while it existed.

**Independent Test**: `core.workspace_history_integration_standalone` with the fix removed fails.

**Acceptance Scenarios**:

1. **Given** the 200-seed run, **When** a restore, undo or redo would change or delete the locked note, **Then** it is
   refused `ws.service.locked`, the store is unchanged, and the run counts it as a lock refusal.
2. **Given** the fix removed (planted), **When** the run executes, **Then** it fails with a lock-bypass message.

### Edge Cases

- Going back to the empty first version of a song that has a locked note: refused (the locked note would be deleted).
- Going back to a version whose locked material equals the head's but carries different locks: stored.
- An agent or a command line without the override: unchanged refusals (`ws.service.not_permitted`,
  `ws.service.lock_override_required`), which come first.
- A stale base token: `ws.service.stale` comes before the lock check, as today.
- A refused undo leaves the undo and redo stacks as they were; pressing Undo again is refused again.
- Classic (non-workspace) songs: unchanged; this id covers the workspace service only.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A restore by the person without the override MUST be refused with `ws.service.locked`, with nothing
  stored, when it would change, move or delete material locked at the head. Given r1 N = A, r2 N = B, r3 N locked, When
  the person restores r1, Then it is refused and head, N and lock are unchanged. Planted-fault test: restoring the
  exemption for going back turns the restore case in `core.workspace_lock_going_back` red.
- **FR-002**: An undo by the person MUST be refused the same way when its target would change material locked at the
  head, leaving the undo and redo stacks unchanged. Given the stale-undo history, When the person undoes, Then it is
  refused `ws.service.locked`. Planted-fault test: same plant turns the stale-undo case red.
- **FR-003**: A redo by the person MUST be refused the same way. Given the stale-redo history, When the person redoes,
  Then it is refused `ws.service.locked`. Planted-fault test: same plant turns the stale-redo case red.
- **FR-004**: Going back MUST still be stored when only lock marks and unlocked material change. Given r2 (edit) and r3
  (lock only), When the person undoes and redoes r3, Then both are stored. Planted-fault test: refusing every lock-mark
  change on going back turns this case red. A locked chord is matched by its place and content (start, length, symbol,
  notes, bass), never by its number in the list. Given chords C, G (locked), A and an F added between C and G, When the
  person undoes the addition, Then it is stored and G is unchanged and locked. Adding or deleting an unlocked chord in
  front of a locked chord is stored too. A moved locked chord is still refused. Planted-fault test: matching by number
  turns the chord case of `core.workspace_lock_going_back` red (research recheck 2026-12-25). Chords are treated like
  notes (research second read 2026-12-26): a locked chord whose content changes while it stays locked is the same
  locked chord changed, not a lock change: a locked chord left without an equal chord takes the key of a locked chord
  of the earlier version left without one, the one at the same start first, otherwise the next in order. So an edit of
  it is refused as locked content, and the lock override may still change it only as today (MG-1226). Given C, G
  (locked) and G changed to Gm in place, still locked, When the person stores it, Then it is refused as locked content.
  `core.lock_rule` and the chord rows of `test_classic_lock_rule` stay green. Planted-fault test: matching by content
  only again turns `core.lock_rule` red.
- **FR-005**: A command line with `--allow-lock-override` MUST keep MG-1226 FR-007/FR-008: its going back may clear a
  lock and change the formerly locked material, recorded with the override author. Given the MG-1226 combined restore,
  When a script runs it with the override, Then it is stored with author `script:lock-override`. Planted-fault test:
  applying the new refusal to the override path turns `core.workspace_lock_override_actor` red.
- **FR-006**: The refusal message MUST name the locked material (as other lock refusals do) and say the way on (owner
  wording). For a restore it says: unlock it first, then restore again. For undo and redo it says that this step cannot
  be undone (redone) while the material is locked, and that to go further back the person unlocks it and restores the
  version they want from History (an unlock is a new step, so Undo would only take the unlock back and Redo would lose its
  list; research recheck 2026-12-25). Given the FR-001 refusal, When its message is read, Then it names N and the way on
  for its kind. Planted-fault test: a message without the material's name fails the check.
- **FR-007**: The history-integration gate run MUST assert after every step that material locked before a step is
  unchanged unless the step was a lock change or an override going back, and MUST count going-back lock refusals.
  Given 200 seeds, When the run ends, Then at least one going-back lock refusal is counted and no bypass is found.
  Planted-fault test: with the FR-001 fix removed the run fails.

### Key Entities

- **Locked material**: notes, chords, tracks and sections marked locked in the head version.
- **Going back**: a restore, undo or redo; it commits a copy of an earlier version.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of tested going-back steps by the person that would change locked material are refused with the song
  unchanged (same head token, same version count).
- **SC-002**: Undo and redo of lock-only changes still succeed in 100% of tested cases.
- **SC-003**: The seeded gate run fails within the 200 seeds when the fix is removed.

## Assumptions

- The studio already shows the service's refusal reason for undo, redo and history restore; only the reason text is new
  (owner wording).
- No provider, network or send is involved: the change is a refusal inside the local workspace service; nothing is
  resent or switched, and the refusal message names material only (track, bar, note identity), no other song content.
- Evidence: the CTest output of the tests named in the FRs (part targeted run and the batch gate's run folder) and the
  planted-fault outcomes in the implementing commit messages.
- The MG-1226 test line that expects the studio person's combined restore to pass changes to expect the refusal; this is
  named in the commit and in the ledger note as a supersession of MG-1226 FR-007 for interactive callers.
