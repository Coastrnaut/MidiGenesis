# Feature Specification: MG-202 Composition state

**Feature Branch**: `worktree-agent-a57c2f0b3686466cf` (spec directory `202-mg-202-composition-state`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-202 Composition state: Shared immutable plan, motif library, timeline, constraints and revision history. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Every agent sees same snapshot and no stale overwrite. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blocker (in-memory, offline, Qt-free; reuses the MG-159 transaction and MG-157 compiler).

- Q: How are revisions and pending changes identified? → A: The initial snapshot is sequence 1; every commit adds 1. Pending change ids are "p1", "p2", ... per state, never reused. The content revision is the MG-159 project revision (`r1-<sha256>`) of plan and score; constraints and locks are part of the snapshot summary, not of the content revision.
- Q: How is "every agent sees the same snapshot" demonstrated? → A: Readers obtain a shared read-only handle; the test compares the canonical snapshot JSON (sequence, content revision, canonical plan, score JSON, motif library, timeline, constraints, locks) of all readers that started on the same sequence, before and after later commits, under 8 concurrent reader threads and one writer thread.
- Q: How does a plan revision and a revert produce the new score? → A: A plan revision compiles the new plan over the current score (MG-157 base composition, so its locks are kept) with the request's seed (default: the current score's seed, or 1 when 0). A revert restores the retained snapshot's plan and score exactly (no recompilation). Both then pass the independent lock invariant.
- Q: Which constraint kinds and owners are allowed? → A: Kinds: genre, mood, tempo, key, meter, duration, form, energy, narrative, motif, harmony, range, exclude, other. Owner is "user" or a role id (lowercase identifier, 1..32 chars). Constraint ids are identifiers (1..64). Values are 1..500 bytes. Only the user may add, replace or remove a constraint owned by "user"; a role may change only constraints it owns.
- Q: Do user-authored changes (including lock updates) also need approval? → A: Yes; there is one path for every author: stage, then approve. A user-facing layer may stage and approve in one gesture, but the state itself never applies an unapproved change. Lock updates target a track by name, a note by id, a chord by index or a section by label, set or clear the score's lock flag, and are accepted only from author "user".

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One shared snapshot for every role (Priority: P1)

Composer roles (lead composer, theorist, melody specialist and the later round-2 roles) work on the same song.
Each role reads the song through a snapshot: the MGL plan, the compiled score of record, the motif library
resolved from the plan, the musical timeline (bars, sections, meter and tempo), the intent constraints, the
locks and the revision history. A snapshot never changes after it is published, so two roles that start from
the same revision see byte-identical content even if a change is committed while they work.

**Why this priority**: Multi-role composition is only coherent when every role reasons about the same music.
Without an immutable shared view, a role can critique bars that another role already rewrote.

**Independent Test**: publish a project, take the current snapshot from several concurrent readers, commit a
change, and verify that all readers that started before the commit hold identical content (same revision
identity and same serialized plan and score), that the old snapshot is unchanged after the commit, and that a
new read returns the new revision.

**Acceptance Scenarios**:

1. **Given** a state at revision 1, **When** eight readers take the snapshot concurrently, **Then** all eight hold the same revision number, the same content revision and the same serialized content.
2. **Given** a reader holding revision 1, **When** a change is committed, **Then** the reader's snapshot still serializes exactly as before and the state's current snapshot is revision 2.
3. **Given** a snapshot, **Then** its motif library lists every theme and phrase of the plan with its exact notes and content identity, its timeline lists the sections with their start bars and lengths, and its total bar count equals the score's.

---

### User Story 2 - No stale overwrite (Priority: P1)

A role proposes a change against the snapshot it read. The change is staged with that base revision. If another
change was committed in the meantime, approving the stale change is refused with a typed reason and nothing is
overwritten; the role must re-read the new snapshot and propose again.

**Why this priority**: Lost updates silently destroy user or role work; this is the feature's acceptance.

**Independent Test**: stage two changes against revision 1; approve the first (revision 2); approving the
second is refused as stale, the score and plan equal revision 2 exactly, and the history holds one new entry.

**Acceptance Scenarios**:

1. **Given** two pending changes on the same base, **When** the first is approved, **Then** the second is refused as stale on approval and the state is unchanged by the refusal.
2. **Given** a change staged against a revision that is not current, **When** it is staged, **Then** it is refused immediately as stale.
3. **Given** a refused or rejected change, **Then** the revision number, plan, score, constraints and history are byte-identical to before.

---

### User Story 3 - Approved, lock-respecting, transactional changes (Priority: P1)

Every change goes through one path: a role or the user submits a change request (MGL transaction, plan
revision, constraint update, lock update or revert); the state validates it, dry-runs it on a copy and reports
the planned difference; the change is applied only when the user approves it. Locked tracks, notes, chords and
sections are never altered by any change (only the user may lock or unlock). All operations of a change are
applied or none.

**Why this priority**: Round-2 scope requires track/chord/note locks, transactional changes and user approvals
for every model- or role-authored edit.

**Independent Test**: lock a chord and a track, stage a change touching each, and verify refusal with typed
reasons at staging and no change of state; stage an allowed change, verify nothing changes until approval and
that approval applies it exactly as previewed.

**Acceptance Scenarios**:

1. **Given** a staged change, **Then** the state is unchanged until a user approval naming the pending change is given.
2. **Given** a change that would alter a locked track, note, chord or section, **When** it is staged, **Then** it is refused with a lock reason and the state is unchanged.
3. **Given** a role-authored lock or unlock request, or a role-authored edit of a user-owned hard constraint, **Then** it is refused as not permitted for that author.
4. **Given** an approved change, **Then** the new revision's score and plan equal the staged preview's result exactly and the history entry records author, rationale, base and new revisions, change kind and the difference summary.

---

### User Story 4 - Revision history and revert (Priority: P2)

The user reviews the history of revisions (who changed what and why) and can revert to an earlier revision.
A revert is itself a new revision (history is append-only) and is subject to the same lock, stale and approval
rules.

**Acceptance Scenarios**:

1. **Given** three committed revisions, **Then** the history lists four records (initial plus three) in order, each linked to its parent.
2. **Given** a revert to revision 1 that does not touch locked material, **When** approved, **Then** the new revision's plan and score equal revision 1's and the history grows by one record of kind revert.
3. **Given** a revert to a revision whose retained snapshot was evicted, **Then** it is refused with a typed reason.

### Edge Cases

- Approving an unknown, already decided or rejected pending change is refused.
- An approval with an empty approver, or naming a different content revision than the pending change was staged on, is refused.
- More than the bounded number of pending changes is refused (oldest are not silently dropped).
- A change whose transaction or plan fails MGL validation or compilation is refused at staging with the MGL diagnostics.
- A change that produces no difference is refused as empty (no no-op revisions).
- A plan revision that would drop a locked track or change a locked section, chord or note is refused even if the compiler would accept it.
- A constraint with an unknown kind, empty value, or duplicate id is refused.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The state MUST publish immutable snapshots, each holding: sequence number, content revision (the MG-159 project revision), plan, score, motif library (resolved themes and phrases with exact notes and identities), timeline (sections with start bar and bars, total bars, meters and tempos of the plan), intent constraints, lock summary (locked track names, note ids, chord indices, section labels) and the parent sequence number.
- **FR-002**: Reading the current snapshot MUST be safe from any number of concurrent readers and MUST return a shared, never-mutated snapshot; a snapshot taken before a commit MUST remain unchanged after it.
- **FR-003**: Every change MUST be staged with the sequence number and content revision it was prepared on; staging on a non-current base and approving a pending change whose base is no longer current MUST be refused as stale, leaving state unchanged.
- **FR-004**: Change kinds: MGL transaction (MG-159 operations), plan revision (a complete new plan compiled over the current score with its locks), constraint update (add, replace, remove), lock update (user only) and revert to a retained earlier revision.
- **FR-005**: Staging MUST validate and dry-run the change on a copy and report the resulting difference (MG-159 score difference, plan paths, constraint ids changed, lock changes); the state MUST NOT change at staging.
- **FR-006**: Every commit MUST pass an independent lock invariant: every locked track, note, chord and section of the current score is present and identical in the result, except as changed by a user-authored lock update. A locked section covers its record and the material inside its bar range on every track (Round 5 fix): the range is [barToTick(startBar), barToTick(startBar + bars)) of the current score's time map, and notes whose sounding interval [start, start + max(duration, 1)) overlaps it, controller events with a tick in it and chords overlapping it must be unchanged (none added, removed, moved or altered). These are the MG-443 region-lock bounds, so a note that crosses the section boundary is protected and a note ending exactly at the section start is not; material outside the range may change.
- **FR-007**: A pending change MUST be applied only by an explicit user approval that names the pending change id and its content revision and carries a non-empty approver; rejection discards it. Roles never receive the state object, only snapshots, so they cannot approve.
- **FR-008**: Authorship rules: only the user may change locks and user-owned constraints; roles may add or change constraints they own (soft or hard) and propose MGL changes. Constraint kinds, id, owner and value rules are those of the Clarifications; user-authored changes need approval too (one path for every author).
- **FR-013**: A plan revision compiles over the current score with the request seed (default current score seed, or 1); a revert restores the retained plan and score exactly; both pass FR-006. A plan that changes PPQ, tempo or meter cannot be compiled over the old time map (MG-157 `mgl.compile.timeline_mismatch`) and is compiled fresh, so FR-006 refuses it whenever locked material exists. Resubmitting the identical plan with the identical seed and no constraint edits is an empty change.
- **FR-009**: The history MUST be append-only with one record per committed revision: sequence, parent, content revision, author, change kind, rationale, approver, difference summary.
- **FR-010**: Bounds: pending changes at most 64, retained snapshots at most 32 (configurable 1..256; the current and initial snapshots are always retained), history at most 100,000 records, constraints at most 256, rationale at most 2,000 bytes; exceeding a bound is a typed refusal.
- **FR-011**: The state and snapshots MUST serialize to deterministic JSON summaries (no file paths, no secrets) for provenance and evidence.
- **FR-012**: The feature MUST live in the Qt-free, network-free core and be covered by a Qt-free standalone check in the core-only build.

### Key Entities

- **Snapshot**: immutable view of one revision (plan, score, motif library, timeline, constraints, locks, sequence, content revision, parent).
- **Intent constraint**: id, kind, value, hard/soft, owner (user or role id), rationale.
- **Change request**: author, base sequence, base content revision, kind, payload, rationale.
- **Pending change**: id, request, preview difference, staged result (kept private), status.
- **Approval**: pending id, content revision, approver.
- **Revision record**: append-only history entry.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In a test with 8 concurrent readers and 1 writer over 50 commits, every reader's snapshot content is unchanged for its lifetime and every reader that started from the same sequence sees identical content (0 mismatches).
- **SC-002**: 100% of stale approvals and stagings in the test suite are refused with the stale reason and leave state byte-identical.
- **SC-003**: 100% of attempted changes to locked material (track, note, chord, section; transaction, plan revision and revert paths) are refused.
- **SC-004**: 0 state changes occur without an approval in the test suite.
- **SC-005**: Existing Debug, Release and core-only test suites continue to pass unchanged.

## Assumptions

- The MGL plan plus compiled score (MG-159 project) is the content of record; the state adds coordination, not a second score.
- Approval identity is in-process (the user-facing layer constructs approvals); a cryptographic approval identity is out of scope.
- Persistence to disk and GUI presentation are out of scope here (later session/UI features); the state is in memory.
- Non-goals: provider calls, role logic (MG-203+), multi-process sharing, merging of conflicting changes (MG-218 defines merge rules; here stale changes are refused).
