# Feature Specification: Locks by track identity, not track name

**Feature Branch**: `feat/mg-829-locks-by-track-id`

**Created**: 2026-12-04

**Status**: Draft

**Input**: User description: "MG-829 (R6-253) Locks by track identity, not track name. Why: theme T33 (End-user reliability); informs paper reasons C07-R3, C07-R4 (inventory.md; moves no claim reason). Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. Behaviour: a lock protects exactly the track it was set on. Acceptance: in a workspace with two tracks named Piano, locking the second refuses an edit of the second and allows an edit of the first and a tempo-only change; a workspace stored before the change opens with ids assigned in stored order and the same locks in force; existing lock tests still pass; tests named here pass. Failure that must be detectable: an edit of an unlocked same-named track is refused, or a migrated workspace loses or moves a lock."

Closes RP-178 finding F2-02 (docs/lab/eng-support/bug-audit/area-2-workspace.md): track locks were matched by track
name, so two tracks with the same name (common after MIDI import) froze each other and even a tempo-only change was
refused as "alters locked material".

## Clarifications

### Session 2026-12-04

- Q: Does the schema change? → A: Only if tracks lack a stable id; then a numbered migration with a test, preserving
  every stored lock. Applied: the stored song format already gives every track a stable identity field, so neither the
  song format version nor the workspace database schema changes and no numbered migration is added; songs whose tracks
  carry no usable identity (zero or duplicated) are repaired in stored order on import and identified in stored order
  by the lock check (FR-002, FR-007, FR-008; the workspace already stores only distinct non-zero identities), and `core.r6_lock_id_migration` proves every stored lock is preserved.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD (FR-010).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A lock protects exactly the track it was set on (Priority: P1)

A person (or an agent acting through the CLI or MCP tools) works on a song whose tracks all have distinct names, or on a
song that has been edited so that a locked track keeps its identity. Every lock check identifies a locked track by its
stable track identity; the track's name is used only to describe it in messages.

**Why this priority**: it is the rule every other scenario builds on; without it no lock decision is trustworthy.

**Independent Test**: `core.r6_lock_by_track_id` builds a song with uniquely named tracks, locks one, and checks
commits and refusals through the shared lock check, the workspace service and the composition state.

**Acceptance Scenarios**:

1. **Given** a song with tracks Bass and Lead and Lead locked, **When** a note of Bass is edited, **Then** the change
   commits.
2. **Given** the same song, **When** a note of Lead is edited, **Then** the change is refused with `ws.service.locked`
   and the refusal names the track by its name and its position (`track:Lead (track 2 of 2)`), and nothing is stored.
3. **Given** the same song, **When** the locked Lead track is renamed, **Then** the change is refused (a rename alters
   the locked track).
4. **Given** the same song, **When** the person's lock change unlocks Lead, **Then** it commits; **When** an agent's
   proposal tries to unlock it, **Then** it is refused with `ws.service.not_permitted`.
5. **Given** a composition state where a lock edit names a track by its identity, **When** the lock edit is applied,
   **Then** exactly that track's lock changes.

---

### User Story 2 - Two tracks with the same name stay independent (Priority: P1)

A person imports a MIDI file with two tracks both named Piano (or renames a track so that two share a name) and locks
the second one.

**Why this priority**: this is the reported failure (F2-02); it blocked every edit of such songs.

**Independent Test**: `core.r6_lock_duplicate_names` uses the RP-178 duplicate-name song (two tracks named Piano) and a
canon song with a track renamed to the name of another, and checks every scenario below.

**Acceptance Scenarios**:

1. **Given** a workspace with two tracks named Piano and only the second locked, **When** a note of the first Piano is
   edited, **Then** the change commits.
2. **Given** the same workspace, **When** only the tempo changes, **Then** the change commits.
3. **Given** the same workspace, **When** a note of the second Piano is edited, **Then** the change is refused with
   `ws.service.locked`, the message names `Piano` and its position (`track 2 of 2`), and nothing is stored.
4. **Given** the same workspace, **When** the person's lock change unlocks only the second Piano, **Then** it commits;
   **Given** both Pianos locked, **When** the person unlocks only one, **Then** it commits and the other stays locked
   (a later edit of the other is still refused).
5. **Given** the same workspace with only the second Piano locked, **When** a manual edit (not a lock change) also
   locks the first Piano, **Then** it is refused because a lock change needs kind `lock_change`.
6. **Given** a canon song whose track ECHO is renamed LEAD (two tracks named LEAD) with the second LEAD locked,
   **When** only the tempo changes, **Then** the change commits.
7. **Given** a MIDI file with two tracks named Piano, **When** it is imported, **Then** both names are kept and each
   track has its own distinct identity.
8. **Given** a composition state lock edit that names a track only by a name shared by two tracks, **When** it is
   applied, **Then** it is refused as ambiguous (`orch.state.invalid_request`) and nothing changes.

---

### User Story 3 - Songs stored before the change keep their locks (Priority: P2)

A person opens a song stored before this change, possibly with tracks that carry no identity (an older project file
or a document written by hand).

**Why this priority**: an upgrade must never lose or move a lock.

**Independent Test**: `core.r6_lock_id_migration` loads stored documents whose tracks lack identities and checks the
scenarios below.

**Acceptance Scenarios**:

1. **Given** a stored song whose two Piano tracks carry no identity and whose second Piano is locked, **When** it is
   opened and imported into a workspace, **Then** each track receives a distinct identity in stored order (first track
   first, starting above every identity already used in the song), and the lock stays on the second Piano.
2. **Given** that migrated song, **When** the first Piano is edited or only the tempo changes, **Then** the change
   commits; **When** the second Piano is edited, **Then** it is refused.
3. **Given** a workspace stored before this change with two tracks named Piano and the second locked (the workspace
   already refuses zero and duplicated track identities, so every stored version carries distinct identities),
   **When** it is reopened, **Then** the stored song is unchanged and the same locks are in force: an edit of the
   first Piano and a tempo-only change commit, an edit of the second Piano is refused. **Given** a song held without
   identities before import, **When** its locks are checked, **Then** its tracks are identified in stored order (the
   k-th track of a name is the k-th track of that name) and the lock stays on the second Piano.
4. **Given** a stored song whose tracks already carry distinct identities, **When** it is opened or imported, **Then**
   no identity changes (the migration is a no-op).

### Edge Cases

- Duplicate identities in a stored song (two tracks with the same non-zero identity): neither identity is usable, so
  both tracks are identified in stored order when locks are checked (FR-002); on import the later duplicate receives a
  new identity in stored order and the earlier one keeps its identity (FR-007).
- A locked track that is deleted, or whose identity disappears from the new version: refused as a lock violation.
- A locked track deleted and re-added with identical content under a new identity while its name is unique: accepted
  as before (name fallback for unique names keeps existing behaviour).
- Renaming a locked track, also in the person's own gesture: refused (a rename alters the locked track; only an
  identity's lock flag change is a lock change).
- A track name containing `#` or a non-ASCII name: the refusal still names the track and its position.
- Locks on notes, chords, sections and regions: unchanged by this feature.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The shared lock check MUST identify each locked track of the earlier version by its stable track identity
  (non-zero and unique within the song) and compare it with the track of the same identity in the new version.
- **FR-002**: When a locked track has no usable identity, or no track of the new version carries its identity, the
  check MUST fall back as follows: when its name is unique in both versions, the name alone identifies it (existing
  behaviour); otherwise, if its identity is not usable, the k-th track with that name in the earlier version (stored
  order) corresponds to the k-th track with that name in the new version; otherwise it has no counterpart (a
  violation).
- **FR-003**: An edit that leaves a locked track unchanged MUST NOT be refused because another track shares its name.
- **FR-004**: The refusal text MUST name each violated track by its name and its position in the earlier version
  (`track:<name> (track <n> of <total>)`; when the name is shared, the key is `track:<name>#<n>`).
- **FR-005**: Lock changes MUST be detected per track identity: locking or unlocking one of several same-named tracks
  is a lock change (needs kind `lock_change` by the person), and the person's unlock of one track exempts only that
  track.
- **FR-006**: A composition-state lock edit MAY name the track by identity; a lock edit that names a track only by a
  name shared by several tracks MUST be refused as ambiguous with `orch.state.invalid_request`.
- **FR-007**: Importing a song (project file, MIDI file, recovery journal) into a workspace MUST keep duplicate track
  names and give every track a distinct identity; tracks without a usable identity receive one in stored order,
  above every identity already used, and every lock flag stays on the same track.
- **FR-008**: The workspace database schema and the stored versions MUST NOT be rewritten; a song already stored in a
  workspace (whose versions always carry distinct non-zero track identities, enforced before this feature) opens with
  the same locks in force; songs held without identities get the stored-order identification of FR-002.
- **FR-009**: Existing lock behaviour for notes, chords, sections and regions, and every existing lock test, MUST stay
  unchanged; existing diagnostic codes are reused, no new code is introduced.
- **FR-010**: The feature is offline only, adds no outbound connection and stays inside the Qt-free core.

### Key Entities

- **Track identity**: the stable, non-zero identity of a track within a song, unique among its tracks; names are not
  identities. An identity is **usable** when it is non-zero and no other track of the same song has it; zero or
  duplicated identities are unusable.
- **Stored order**: the order in which the song lists its tracks (the order shown in the track list and kept in the
  stored song); "the k-th track of a name" counts only tracks with exactly that name, from the first, starting at 1.
  Positions in refusal text count all tracks in stored order, starting at 1.
- **Lock violation key**: the text naming a violated lock; for tracks `track:<name>` (unique name) or
  `track:<name>#<position>` (shared name).

## Success Criteria *(mandatory)*

- **SC-001**: In the duplicate-name song, 3 of 3 accepted changes (edit of the unlocked Piano, tempo-only change,
  unlock of the locked Piano) commit and 1 of 1 edit of the locked Piano is refused (`core.r6_lock_duplicate_names`).
- **SC-002**: In the migration fixtures, 100% of stored locks remain on the same tracks after open and import, and
  identities are assigned in stored order (`core.r6_lock_id_migration`).
- **SC-003**: The three named tests pass and the full Release test suite (including every existing lock test) passes
  with 0 failures.
- **SC-004**: 100% of the track-lock refusals asserted in the three named tests name the track and its position.

## Assumptions

- Tracks already carry a stable identity in the stored song format; no numbered schema migration is needed (Q1).
- The track-identity repair for imports runs only when a track lacks a usable identity; songs with distinct identities
  are imported byte-for-byte as before.
- Lock summaries in stored versions keep listing locked tracks by name, so stored version hashes do not change.
- Offline only, 0 USD, zero outbound connections.

## Evidence

- `.autonomy/evidence/MG-829/lock-identity.md`: commands, exit codes, log sha256 and revision of the named-test and
  full-suite runs.
