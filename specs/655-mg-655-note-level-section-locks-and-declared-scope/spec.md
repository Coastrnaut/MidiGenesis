# Feature Specification: Note-level section locks and declared scope

**Feature Branch**: `feat/mg-655-note-locks`

**Created**: 2026-12-04

**Status**: Draft

**Input**: User description: "MG-655 (R6-029) Note-level section locks and declared scope. Why: theme T11 (Edit-contract measurement); informs paper reasons C07-R3, C07-R4 (inventory.md; moves no claim reason). Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. What must be true when done: lock grain is the same on every path (C07-R3/R4). Acceptance scenarios: a whole-score commit changing a locked section's notes is refused; out-of-scope changes refused; tests pass. Failure that must be detectable: any path changes locked notes."

## Background

A person can lock a section of a song (for example the approved chorus). Research (inventory C07-R3, C07-R4) found that the
protection of a locked section depended on the path a change took: typed region edits refused edits to its notes, a
whole-score commit compared the section record (Round 5 added its notes), and a selective merge of another branch
checked notes, tracks and region locks one by one but not the section's notes, so a merge touching them was refused
as a whole instead of being reported note by note. A change also could not say which part of the song it meant to
touch, so a proposal that silently edited notes elsewhere was accepted. This feature makes the lock grain the same on
every versioned path and lets a change declare its scope.

## Clarifications

### Session 2026-12-04

- Q: How are projects saved before this feature treated? → A: Lock metadata is reinterpreted at the new grain; no notes are migrated or rewritten (FR-010).
- Q: Where is the lock check today? → A: In the workspace service commit path and the selective merge path, both over the shared region-lock rules; there is no separate workspace state module. The shared scope check is called from both (FR-004).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD (FR-011).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A locked section protects its notes on every commit (Priority: P1)

A person locks the chorus. Any later whole-score change, whether the person's own edit or an agent proposal, that adds,
removes, moves or alters a note sounding inside the chorus is refused, and the refusal names the section and the notes
that would have changed. Nothing is stored.

**Why this priority**: this is the edit contract the paper reports (C07-R3); a silent change to locked notes is the
failure the feature must make detectable.

**Independent Test**: `core.r6_section_lock_notes` commits whole scores and agent proposals that touch notes of a locked
section and checks the refusal, its note list and that the branch head did not move.

**Acceptance Scenarios**:

1. **Given** a song whose section "chorus" (bars 3-4) is locked and an unlocked track with notes inside those bars,
   **When** the person commits a whole score that changes the pitch of one of those notes, **Then** the commit is refused
   with `ws.service.locked`, the message names `section:chorus` and the changed note id, and the branch head is unchanged.
2. **Given** the same locked section, **When** an agent submits an agent proposal on a draft branch that adds a note
   inside bars 3-4 or deletes one there, **Then** the proposal is refused with `ws.service.locked` and nothing is stored.
3. **Given** the same locked section, **When** a whole-score commit changes only notes outside bars 3-4 (including a note
   that ends exactly at the section start), **Then** the commit succeeds.
4. **Given** the same song, **When** the person unlocks the section with a lock change and then edits a chorus note,
   **Then** both commits succeed (only the person may lock or unlock, unchanged).

---

### User Story 2 - A selective merge drops and reports clashing notes in a locked section (Priority: P1)

A person merges another branch into a target branch whose chorus is locked. Incoming note changes inside the locked
chorus are not taken: each appears as a `locked` conflict and in the merge's dropped-note report, the rest of the merge
is staged normally, and the staged result never changes a locked note.

**Why this priority**: the merge path is the second way material reaches a branch; the lock grain must match the commit
path (C07-R3).

**Independent Test**: `core.r6_section_lock_notes` stages and commits selective merges whose incoming side edits, adds
and removes notes inside and outside a locked section.

**Acceptance Scenarios**:

1. **Given** a target branch with locked section "chorus" and an incoming branch that changed one chorus note and one
   verse note, **When** the person stages the merge, **Then** the verse change is applied, the chorus change is a `locked`
   conflict, the dropped-note report lists that chorus note, and the staged result keeps the chorus note as on the target.
2. **Given** the incoming branch added a new note inside the locked chorus, **When** the merge is staged, **Then** the new
   note is not in the staged result and is listed in the dropped-note report.
3. **Given** a merge with only changes outside the locked section, **When** it is staged and committed, **Then** the
   commit succeeds and the dropped-note report is empty.
4. **Given** any staged merge, **When** its result is compared with the target version, **Then** no note sounding inside a
   locked section differs.

---

### User Story 3 - A change declares its scope and is refused when it reaches outside it (Priority: P2)

An agent (or a person, or an experiment runner through the CLI or MCP) proposing an edit to the bass in bars 5-8 can
declare that scope with the change. If the submitted score changes any note outside the declared tracks and bars, the
change is refused with `ws.service.out_of_scope` naming those notes; changes inside the scope commit normally. A change
without a declared scope behaves as before (whole song).

**Why this priority**: declared scope turns edit locality (C07-R4) from an MGL-only property into a commit-time check.

**Independent Test**: `core.r6_declared_scope` commits changes with and without declared scopes, inside and outside them,
on the commit path and through a selective merge (whose merge scope is its declared scope).

**Acceptance Scenarios**:

1. **Given** a change that declares track Bass, ticks [7680, 15360), **When** it changes only Bass notes starting in that
   range, **Then** it commits.
2. **Given** the same declared scope, **When** the submitted score also changes a Lead note or a Bass note at tick 0,
   **Then** the commit is refused with `ws.service.out_of_scope`, the message lists the out-of-scope note ids, and nothing
   is stored.
3. **Given** the same declared scope, **When** the change adds a note outside it or deletes one outside it, **Then** it is
   refused with `ws.service.out_of_scope`.
4. **Given** a declared scope that is malformed (end not after start, only one bound, a negative start, more than 256
   tracks, a track listed twice, or a track id present in neither version), **When** it is submitted, **Then** it is refused with `ws.service.scope` before any
   music is compared.
5. **Given** a change without a declared scope, **When** it changes notes anywhere (outside locks), **Then** it commits
   exactly as before this feature.
6. **Given** a selective merge staged with a track and region scope, **When** it is staged, **Then** the shared scope check
   confirms that its result changes no note outside that merge scope (otherwise staging is refused with
   `ws.merge.out_of_scope`).

### Edge Cases

- A note that starts before the locked section and sounds into it is protected (sounding interval overlap); a note that
  ends exactly at the section start is not.
- A locked section with an invalid bar range (negative start, zero bars, overflow) protects its record only, as today.
- Several locked sections: a change touching any of them is refused; the message lists each section once.
- A note moved from inside a declared scope to outside it is in scope (its start on either side is inside), matching
  the merge scope rule.
- Track header changes, chords, sections, controller events and the plan are not governed by the declared scope; locks
  still govern them.
- A merge that removes a whole track (a track-level item) is not refused by the merge-scope check for that track's notes.
- Lock changes (kind `lock_change`) and restore, undo and redo keep their existing rules; a declared scope on them is
  checked the same way when present.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A locked section MUST protect every note, on every track, whose sounding interval overlaps the section's bar
  range, on the commit path (manual edits, MGL compiles, agent proposals, approvals, merges, restores).
- **FR-002**: A refused commit MUST name each violated section once (`section:<label>`) and the ids of the protected notes
  that would change (added, removed, moved or altered; at most 20 ids plus a count), with code `ws.service.locked`;
  nothing is stored.
- **FR-003**: The selective merge MUST treat an incoming note change (edit, move, addition or deletion) whose current or
  incoming version sounds inside a locked section of the target as a `locked` conflict, never apply it, and list the
  note id in the merge's dropped-note report (ids sorted ascending, each once; empty when nothing was dropped).
- **FR-004**: The commit path and the merge path MUST use one shared check for section-lock note protection and declared
  scope, so the grain is identical on both paths.
- **FR-005**: A change MAY declare a scope: a set of track ids (empty = every track) and an optional half-open tick range
  (absent = whole song). A note is in scope when it is on a declared track and its start, in the version before or after
  the change, lies in the range.
- **FR-006**: A change with a declared scope MUST be refused with `ws.service.out_of_scope` when any note outside the scope
  is added, removed, moved or altered; the message lists those note ids (at most the first 20, plus a count).
- **FR-007**: A malformed declared scope MUST be refused with `ws.service.scope`.
- **FR-008**: A change without a declared scope MUST behave exactly as before this feature.
- **FR-009**: A staged selective merge MUST be checked with the shared scope check against its merge scope and refused
  with `ws.merge.out_of_scope` if its result changes a note outside that scope.
- **FR-010**: Lock metadata of existing projects MUST be reinterpreted at the new grain without migrating or rewriting any
  note; stored projects and their hashes are unchanged.
- **FR-011**: The feature MUST stay offline (zero outbound connections, 0 USD) and in the Qt-free core.

### Key Entities

- **Locked section**: a section of the song marked locked by the person; protects the notes sounding in its bars.
- **Declared scope**: the tracks and tick range a change says it will touch.
- **Dropped-note report**: the ids of incoming notes a merge did not take because they touch locked material.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In `core.r6_section_lock_notes`, 100% of whole-score commits and agent proposals that change a note inside a
  locked section are refused, and 0 of them move the branch head.
- **SC-002**: In `core.r6_section_lock_notes`, every staged merge leaves 0 notes inside a locked section different from the
  target version, and every dropped incoming note change appears in the dropped-note report.
- **SC-003**: In `core.r6_declared_scope`, 100% of changes that touch a note outside their declared scope are refused, and
  100% of changes that stay inside it commit.
- **SC-004**: All existing workspace, merge and lock suites stay green (full Release ctest).
- **SC-005**: Evidence logs for both named tests are stored under `.autonomy/evidence/MG-655/`.

## Assumptions

- The note grain of a locked section is the sounding-interval overlap already used by region locks.
- The declared scope governs notes only; other material stays under the lock rules.
- The declared scope is a property of one change request; it is not stored in the project (the text `scope` field keeps
  being recorded as before).
- Exposing the declared scope as CLI and MCP parameters belongs to the studio CLI features (R6-067); this feature provides
  the service behaviour they call.
