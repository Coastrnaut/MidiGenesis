# Feature Specification: MG-2440 stale gesture: intervening change and reapply; discarded redo stays reachable (extends MG-327)

**Feature Branch**: `feat/r7-g113-build` (folder `specs/2440-mg-2440-extends-mg-327-document-bridge`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2440, rule-8 addition to the passed MG-327 document bridge (source R8-167, units codex-wave-009:276 and :277). AC-1: intervening change shown with reapply (test backlog.r8_167.ac01). AC-2: assertion that a discarded redo revision stays reachable (test backlog.r8_167.ac02). Each fails when planted with MG-327's passed behaviour."

## Context

MG-327 made each studio gesture one version on the workspace branch. When another writer (an agent, a second window,
the autosave of another view) commits first, the person's gesture is refused as stale and the studio moves to the new
head: the gesture is lost and the person is not told what changed in between. MG-327 also turned undo and redo into
appended versions; a new edit after an undo clears the redo step, but nothing proves the version that redo would have
restored is still kept.

## Clarifications

### Session 2026-12-22

- Q: How is "the base is not in this branch's history" decided when the history is long? → A: The history is read newest first up to the service's history limit; reaching the base ends the list; reaching the branch's first version without the base is `ws.reapply.base`; reaching the limit first returns the versions read with `truncated` set (reapply still works, since the merge uses the base content itself).
- Q: Does the song plan take part in the comparison of the person's change? → A: No. The person's side is the base version with only the edited song in place (plan and constraints of the base kept), so an attached plan never shows up as a clash; the stored version then follows the bridge's manual-edit plan rules (MG-328).
- Q: Which merge scope does a reapply use? → A: The whole song: every track, notes, chords, sections and constraints; song-wide parts (tempo, key) follow the MG-3563 rules of the merge.

## Scope

- **In scope**: the song-workspace behaviour behind AC-1 (what changed in between, and a reapply of the person's own
  change on the new head) and the proof of AC-2. Both live in the Qt-free core, beside the document bridge, so every
  front end (studio, CLI, MCP) can use them.
- **Out of scope (proposed split)**: the piano-roll notice and its Reapply button. They belong to the studio window,
  which another slot changes this wave. Proposed split id for the lead: "Piano-roll notice of an intervening change with
  a Reapply button", calling the two functions of this feature. No existing behaviour changes here: a stale gesture is
  still refused exactly as before; reapply happens only when a caller asks for it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See what changed before my gesture landed (Priority: P1)

A musician drags notes while an agent's approved proposal lands first. The gesture is refused as stale. The studio (or
any front end) can now ask what was committed on the branch since the version the gesture started from, and show it:
each version with its number, kind of change, author and label, oldest first.

**Why this priority**: AC-1's "intervening change shown".

**Independent Test**: Commit a base, then two versions by another writer; ask for the intervening change from the base.

**Acceptance Scenarios**:

1. **Given** a base version B and two later versions V1 (agent approval) and V2 (manual edit) on the branch, **When**
   the intervening change since B is asked for, **Then** it lists V1 then V2 with their sequence numbers, kinds,
   authors and labels, and nothing else.
2. **Given** the head is still B, **When** it is asked for, **Then** the list is empty.
3. **Given** a base that is not on this branch's history (another branch's version), **When** it is asked for, **Then**
   it is refused (`ws.reapply.base`) and nothing is read beyond the history.

---

### User Story 2 - Reapply my gesture on the new head (Priority: P1)

The musician chooses Reapply. The person's own change (from the base to what they edited) is carried onto the new head.
When it touches nothing the intervening change touched, it is stored as one new version by the person, labelled
"reapply: <label>", through the normal stale and lock checks. When both changed the same note, track, chord or
section, nothing is stored and the person is told which items clash and what changed in between.

**Why this priority**: AC-1's "with reapply".

**Independent Test**: Base with four notes; another writer changes note 1; the person's stale gesture changed note 3;
reapply stores one version holding both changes. A second case where both changed note 1 is refused with that note.

**Acceptance Scenarios**:

1. **Given** a stale gesture that changed only items the intervening change left alone, **When** it is reapplied,
   **Then** exactly one version of kind manual_edit by the person is stored, labelled "reapply: <label>", holding the
   intervening change and the person's change.
2. **Given** a stale gesture that changed an item the intervening change also changed, **When** it is reapplied,
   **Then** no version is stored, the head is unchanged, the refusal (`ws.reapply.conflicts`) names each clashing
   item, and the preview of the same reapply lists the clashes and the intervening versions.
3. **Given** the intervening change locked the item the gesture changed, **When** it is reapplied, **Then** it is
   refused as a clash (reason locked) and nothing is stored.
4. **Given** the gesture's change is already contained in the new head (or is empty), **When** it is reapplied,
   **Then** nothing is stored and it reports "nothing to reapply" (`ws.bridge.noop`).
5. **Given** a read-only workspace, **When** it is reapplied, **Then** it is refused as read-only and nothing is stored.

---

### User Story 3 - A discarded redo step stays in the history (Priority: P2)

After undo then a new edit, redo is no longer offered, but the version redo would have restored is still kept: it can
be opened by its id, it is in the branch history and the revision graph verifies.

**Why this priority**: AC-2, a test addition that pins a guarantee MG-327 relied on.

**Independent Test**: Edit A, edit B, undo, edit C; then read B's version.

**Acceptance Scenarios**:

1. **Given** edits A then B, an undo, then edit C, **When** B's version is opened by id, **Then** it opens with exactly
   B's score, redo is not offered, B is in the branch history, and the revision graph verifies with no defect.

### Edge Cases

- The base is a version of another branch or workspace: refused (`ws.reapply.base`), never treated as the current head.
- The head moves again while a reapply is prepared: the commit is refused as stale like any edit; nothing is half stored.
- A plan attached to the song: the reapplied version follows the manual-edit plan rules of MG-328 (detached, never
  recompiled); a plan change in the intervening change is never merged into the person's change.
- More than the history limit of versions in between: the list is bounded by the service's history limit and says it
  was cut (`truncated`).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The core MUST offer the intervening change of a branch since a base version: the versions after the base
  on that branch, oldest first, each with sequence number, change kind, author and label; empty when the head is the
  base; refused with `ws.reapply.base` when the base is not in the branch's history; marked `truncated` when the history
  limit cut it.
- **FR-002**: The core MUST offer a reapply of a person's stale gesture given its base version, the edited song and a
  label: a three-way combination of the person's change onto the current head using the existing merge rules (MG-384),
  stored when clean as exactly one manual_edit (or lock_change, by the bridge's rule) version of the person labelled
  "reapply: <label>" through the document bridge's normal path.
- **FR-003**: A reapply whose change clashes with the intervening change (both_changed, delete_modify, add_add, locked,
  missing_track) MUST store nothing (head and undo state unchanged) and MUST be refused with `ws.reapply.conflicts`,
  whose message names every clashing item as `kind:identity (reason)`. The same clashes, the items that would be taken
  and the intervening list MUST be available from a reapply preview with the same inputs, which never stores anything.
- **FR-004**: A reapply MUST NOT bypass any check: stale, lock, read-only and validation refusals of the service apply
  unchanged, and on any refusal the head and undo state are unchanged.
- **FR-005**: Nothing of the existing behaviour changes: a stale gesture is still refused as before; reapply runs only
  when called. No stored song, seeded output or golden changes.
- **FR-006**: The guarantee of AC-2 MUST be pinned by a test: a redo target discarded by a new edit after undo stays
  readable by id with its exact score, stays in the branch history and the revision graph verifies.
- **FR-007**: Both tests MUST show they can fail with a planted fault: AC-1 with the MG-327 passed behaviour (the stale
  gesture is simply dropped: no version and no intervening list), AC-2 with a store that forgets the discarded version.
- **FR-008**: The new code is part of the Qt-free core (no Qt, no network) and touches no existing document-bridge file.

### Key Entities

- **Intervening version**: sequence, revision id, change kind, author label, scope label.
- **Intervening change**: the list of intervening versions and a `truncated` flag.
- **Reapply outcome**: the stored version (when clean), the items taken from the person's change, or the clashes; a preview gives the same outcome without storing.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the AC-1 test, 100% of the intervening versions are listed in order with the right kind and author, a
  clean reapply stores exactly 1 version holding both changes, and each of the 4 refusal cases (clash, locked, nothing
  to reapply, read-only) stores 0 versions.
- **SC-002**: In the AC-2 test, the discarded redo version opens byte-identical by id and the graph check reports 0
  defects.
- **SC-003**: Each test fails on its planted fault.
- **SC-004**: The diff touches no existing document-bridge, studio or golden file.

## Assumptions

- Owner start: decisions 311 and 323; the lead binds the id.
- "Shown" in AC-1 is met in the core by a listing every front end can display; the piano-roll rendering is the split
  named in Scope (lead default, reversible).
- The merge rules of MG-384 decide what clashes; no new clash rule is added.
