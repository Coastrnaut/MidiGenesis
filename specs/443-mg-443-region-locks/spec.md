# Feature Specification: MG-443 Region locks

**Feature Branch**: `443-mg-443-region-locks`

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-443 Region locks: Protect section/track/chord/note ranges and display reason. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Lock changes user-only and durable; AI respects exact bounds. Preserve existing functionality and approved Round 3 decisions."

**Dependency and data ownership**: Depends on MG-442. Today a person can lock a whole track, a single note, a single
chord or a whole section, without a stated reason. This feature adds region locks: a time range (exact start and end
positions, shown as bars and beats) over all tracks or chosen tracks, protecting notes, controller events and/or
chords, each with a reason written by the person. A region lock is part of the song version (so it is saved, versioned,
undone and restored like the music). Only the person can add, change or remove a region lock; every path that changes
music - manual edits through the editors' existing checks, agents, the workbench, the composer session, the MCP
assistant and arrangement features - is refused when it would change protected material. The existing per-item locks
keep working unchanged.

## Clarifications

### Session 2026-11-30

Autonomous run (worktree agent rules): documented reversible defaults, not owner approvals. No owner blocker found.

- Q: How does the workspace know a change touched region locks, so only the person may make it? → A: The region locks are part of the version's lock summary (each lock contributes a key "region:<id>" plus a digest of its range, tracks, kinds and reason). Any difference in that summary is a lock change, which the workspace already restricts to the person with kind lock_change; agents are refused.
- Q: When the person removes a lock, may the same version also change the material it protected? → A: Yes, exactly like the existing per-item locks: a removed lock is exempt from the check in that version; locks that remain are still enforced.
- Q: How are region lock ids assigned? → A: "rl<n>" where n is one more than the highest existing number (starting at 1); ids are never reused within a song's current lock list.
- Q: What does "fail closed" mean for malformed stored lock data? → A: The violation check reports "region:malformed" for any change of music while the stored data cannot be read; only a change that repairs or removes the stored data (a person's lock change) is accepted.
- Q: Does legacy mode (no workspace) enforce region locks on manual edits? → A: Enforcement is the shared lock check, which every versioned change in a workspace, every agent/candidate/assistant path and the arrangement features already call. Direct manual edits in legacy mode have no version check today; this feature does not add one (documented limitation; the workspace is the target mode).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Protect a range with a reason (Priority: P1)

The musician selects bars 9-16 (or a section, a track over a range, the chords of a range, or the notes of a range) and
locks it with a reason such as "final vocal melody - keep". The lock appears in the region lock list with its exact
range, tracks, what it protects and the reason.

**Why this priority**: The person decides what AI and bulk tools may not change, and why.

**Independent Test**: Adding a lock from each scope (section, track range, chord range, note range, free range) records
the exact range, tracks, protected kinds and reason; the song's music is unchanged; one undo step removes it.

**Acceptance Scenarios**:

1. **Given** a section "chorus" at bars 9-16, **When** the musician locks the section with a reason, **Then** a region lock covering exactly the section's first to last tick on all tracks, protecting notes, controller events and chords, is listed with the reason.
2. **Given** an empty reason, **Then** the lock is refused with "a reason is required".
3. **Given** a lock was added, **When** undo is used, **Then** the lock disappears and the music is identical.

---

### User Story 2 - Everyone respects the exact bounds (Priority: P1)

Any change that would add, remove, move or alter protected material inside a locked region is refused with the lock's
reason; a change one tick outside the region is allowed. This holds for agents (draft-branch candidates), the
workbench, the composer session, the assistant over MCP and arrangement features, because they all use the same lock
check the workspace applies to every version.

**Why this priority**: Acceptance - AI respects exact bounds.

**Independent Test**: For a region [start, end) on one track, an agent proposal changing a note that sounds inside the
region is refused; a proposal changing a note that ends exactly at the start, or starts exactly at the end, is accepted;
other tracks are unaffected unless the lock covers all tracks.

**Acceptance Scenarios**:

1. **Given** a region lock on the lead from bar 9 to bar 17 (exclusive), **When** an agent proposes moving a lead note that starts in bar 12, **Then** it is refused naming the lock and its reason.
2. **Given** the same lock, **When** an agent proposes changing a lead note that ends exactly at the region start, **Then** it is accepted.
3. **Given** the same lock, **When** an agent proposes adding a new lead note inside the region, **Then** it is refused.
4. **Given** a chords-only region lock, **When** a proposal changes notes but not chords in the region, **Then** it is accepted; changing a chord there is refused.

---

### User Story 3 - Only the person changes locks; locks are durable (Priority: P1)

Adding, changing or removing a region lock is a person's action. An agent proposal that adds, removes or alters a
region lock is refused. Locks are saved with the song: they survive saving and reopening the workspace or the
song file, appear in version history, and restoring an earlier version restores its locks.

**Why this priority**: Acceptance - lock changes user-only and durable.

**Independent Test**: In a workspace, an agent commit that changes the region lock list is refused; a person's lock
change is committed as a lock-change version; after reopening, the locks are identical; a v1 song file round-trips them.

**Acceptance Scenarios**:

1. **Given** an agent candidate that removes a region lock, **Then** it is refused as "only the person can lock or unlock material".
2. **Given** a saved and reopened workspace, **Then** the region locks and reasons are identical.
3. **Given** a song without region locks, **Then** its saved bytes and version hashes are exactly as before this feature.

### Edge Cases

- Range end not after start, negative start, or a range beyond 2^40 ticks: refused.
- Tracks named in a lock that are later removed: removing a track that has protected material is itself a change to protected material and is refused; a lock on a track that no longer exists is shown as "track missing".
- Overlapping region locks: allowed; a change is refused if any covering lock protects it; all reasons are shown.
- Notes that start before a region and sound into it are protected (they sound inside the range).
- Up to 256 region locks per song; reasons 1..200 characters, no control characters.
- Malformed stored lock data (hand-edited file): the song still opens; the data is reported and treated as protecting the whole song (fail closed) until the person repairs or removes it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A region lock MUST record an id, an exact tick range [start, end), the tracks it covers (all, or a list of stable track ids), the kinds it protects (notes, controller events, chords; at least one), a reason (1..200 characters) and the scope it was created from (section, track, chord, note, range).
- **FR-002**: Creating locks from a section, a track over a range, the chords of a range, the notes of a range and a free bar range MUST map to exact ticks (section and bar boundaries from the song's time map).
- **FR-003**: Protected material: notes on covered tracks whose sounding interval overlaps the range; controller events on covered tracks whose tick is inside the range; chords whose interval overlaps the range. A change is a lock violation when the protected material of any lock differs before and after (added, removed, moved, shortened or altered).
- **FR-004**: The violation check MUST be part of the single lock check used by every versioned change and by every agent/assistant/workbench/session path, so all of them refuse violations with the lock id and reason.
- **FR-005**: Adding, changing or removing a region lock MUST be allowed only to the person and committed as a lock change (one undo step in the studio, one lock-change version in a workspace); any other actor's change to region locks MUST be refused.
- **FR-006**: Region locks MUST be stored with the song version so they survive save/reopen, appear in history and are restored with a version; songs without region locks MUST keep their exact stored bytes and hashes.
- **FR-007**: The region lock panel MUST list every lock with range (bars and beats), tracks, protected kinds and reason, let the person add (from each scope) and remove locks with the keyboard, and explain a refusal by naming the lock and its reason.
- **FR-008**: The feature MUST NOT contact any network service.
- **FR-009**: Region lock ids, removal exemption and malformed-data handling MUST follow Clarifications.

### Key Entities

- **Region lock**: id, start tick, end tick, track ids (empty = all), kinds, reason, scope.
- **Lock violation**: lock id, reason, the first offending item.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For every tested boundary (one tick inside/outside both ends, notes ending at start, starting at end, sounding across), the check accepts or refuses exactly as FR-003 defines - 100%.
- **SC-002**: 100% of tested agent, workbench-candidate and assistant paths that change protected material are refused, and none that only change unprotected material is refused.
- **SC-003**: 100% of tested lock changes by non-persons are refused; person lock changes are one undo step / one lock-change version.
- **SC-004**: Locks round-trip unchanged through workspace reopen and song file save/load; songs without region locks keep byte-identical saved forms.

## Assumptions

- Region locks live in the song's metadata (key `locks.regions`, written only when at least one lock exists), so existing fixtures and hashes are unchanged and every path that stores the song stores them.
- Tempo and metre changes are not region-protected in this feature (they belong to the conductor; noted as a limitation).
- The panel is undocked until the studio shell hosts it; capability-map rows record it.
- Editors' manual gestures go through the workspace lock check in attached mode; in legacy mode direct manual edits are not version-checked (see Clarifications), while agent, candidate, assistant and arrangement paths are.
