# Feature Specification: MG-383 Version diff

**Feature Branch**: `worktree-agent-aec94cfe4f4226745` (spec directory `383-mg-383-version-diff`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-383 Version diff: Compare notes, chords, section metadata, plan and constraints by stable identity. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Independent fixtures detect additions/removals/moves and changed locks. Preserve existing functionality and approved Round 3 decisions."

**Design basis**: autocreator.md section 5 "Persistent history and privacy" ("three-way diff using common ancestor with
stable IDs"). This feature delivers the two-way comparison of any two retained versions that MG-384 (selective merge)
and MG-385 (three-way conflict contract) build on. Builds on MG-320 (revision envelope: score with stable note and
track IDs, plan state, constraints, lock summary), MG-377 (revision graph), MG-380 (named versions) and MG-382
(branches). Existing comparison code (MG-445 timeline comparison, orch::upstreamChange, workbench diff) is reused where
it fits and is not replaced.

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker identified.

- Q: What identity do chords and sections use, given they carry no stable ID in the score? → A: Position: a chord is
  identified by its start tick, a section by its start bar. A chord whose start moves is reported as removed plus added
  (documented limitation); notes and tracks use their stable IDs, so their moves are reported as moves.
- Q: What counts as a note "move"? → A: The same note ID with a different start tick or in a different track. Pitch,
  duration, velocity, articulation and lock changes are reported as separate changed fields of the same note.
- Q: How are plan differences reported without compiling MGL? → A: By plan state (none, attached, detached), plan
  content hash and detach reason only; the plan text is never recompiled or interpreted.
- Q: Which versions can be compared? → A: Any two retained versions named by revision id, branch head or named version;
  comparing a version with itself gives an empty diff.
- Q: How is "independent fixture" demonstrated? → A: The test builds expected change lists by hand for constructed
  fixtures and checks a brute-force oracle (field-by-field over every ID) on seeded random edits; the oracle does not call
  the diff code.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - What changed between two versions (Priority: P1)

The musician picks two versions (e.g. main and the "Darker chorus" alternative, or two points in history) and sees,
per track, which notes were added, removed, moved or changed, plus changes to tracks, chords, sections, plan and
constraints.

**Why this priority**: Every later merge, restore and review decision starts from an exact comparison.

**Independent Test**: Hand-built fixtures with known additions, removals, moves (start and track) and field changes;
the diff lists exactly those, by stable ID, in a deterministic order.

**Acceptance Scenarios**:

1. **Given** a note added, one removed and one moved to another start tick, **When** compared, **Then** exactly one
   added, one removed and one moved note are reported with their IDs.
2. **Given** a note moved to another track, **When** compared, **Then** it is reported once as moved (track change),
   not as removed plus added.
3. **Given** the same version twice, **When** compared, **Then** the diff is empty.

---

### User Story 2 - Lock changes are visible (Priority: P1)

Locking or unlocking a note, track, chord, section or region between versions is reported as a lock change of that
item, separately from content changes.

**Independent Test**: Toggle each lock kind in a fixture; each is reported once with before/after state.

**Acceptance Scenarios**:

1. **Given** a note locked in the newer version only, **When** compared, **Then** one lock change (unlocked -> locked)
   for that note is reported and no content change.
2. **Given** a region lock added, **When** compared, **Then** one region lock change is reported.

---

### User Story 3 - Song-level differences (Priority: P2)

Chords (by start), sections (by start bar: label, type, length, energy, tension), plan (state, content, detach reason)
and intent constraints (by ID) are compared; song settings (title, key, key changes, tempo/meter map) too.

**Independent Test**: Change one item of each kind; each appears once in its category.

**Acceptance Scenarios**:

1. **Given** a chord symbol changed at bar 3, **When** compared, **Then** one modified chord at that start is reported.
2. **Given** an attached plan in one version and a detached plan in the other, **When** compared, **Then** the plan
   difference names both states and the detach reason.
3. **Given** a constraint added and another edited, **When** compared, **Then** one added and one modified constraint.

### Edge Cases

- Unknown revision, branch or name: refused (ws.diff.unknown); nothing written.
- Stored content that fails verification: refused with the content error.
- Very large songs: comparing two 100,000-note versions completes (bounded by sorting by ID).
- A note ID reused for unrelated material (impossible within one branch; possible across independently created
  branches after a fork): reported as a modification of that ID (documented; MG-384 handles ID collisions).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Comparing any two retained versions MUST report note additions, removals, moves (start or track) and field
  changes (pitch, duration, velocity, articulation, motif reference) by stable note ID.
- **FR-002**: Track additions, removals and field changes (name, role, channel, program, engine, group, mute, solo) MUST
  be reported by stable track ID; controller-event changes per track are reported as a count.
- **FR-003**: Chord changes MUST be reported by start tick; section changes by start bar.
- **FR-004**: Lock changes (note, track, chord, section, region) MUST be reported separately from content changes.
- **FR-005**: Plan differences MUST be reported as state, content hash and detach reason, without compiling.
- **FR-006**: Constraint differences MUST be reported by constraint ID (added, removed, modified fields).
- **FR-007**: Song settings (title, key, key changes, time map) differences MUST be reported.
- **FR-008**: The result MUST be deterministic (sorted by ID or position) and empty for identical content.
- **FR-009**: Comparing writes nothing and needs no provider or network.
- **FR-010**: Versions are named by revision id, branch name or id, or named version; unknown ones are refused with
  ws.diff.unknown.
- **FR-011**: A plain-language summary (counts per category) is available for display and screen readers.

### Key Entities

- **Version diff**: from/to revision, per-category change lists and counts.
- **Note change**: ID, kind (added, removed, moved, changed), track before/after, changed fields, before/after values.
- **Lock change**: subject kind and identity, locked before/after.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Hand-built fixtures: 100% of planted additions, removals, moves and lock changes detected with 0 extras.
- **SC-002**: 500 seeded random edit sequences match the independent oracle exactly.
- **SC-003**: Comparing identical versions yields 0 changes in every category.
- **SC-004**: A 100,000-note comparison completes in an optimized build within 2 seconds on the development host
  (reported, not a universal claim).

## Assumptions

- Chords and sections have no stable IDs; position identity is used (no migration to add IDs).
- Controller events have no IDs; they are compared per track as an ordered list and reported as changed/unchanged with
  counts.
- No GUI comparison view in this feature; the existing MG-445 timeline comparison stays; the summary text is provided
  for later views.

## Non-goals

- Merging (MG-384), conflict resolution UI (MG-385), restore (MG-386), audio comparison.
