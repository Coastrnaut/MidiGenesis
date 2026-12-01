# Feature Specification: MG-380 Named versions

**Feature Branch**: `worktree-agent-a2bcd5c1937cd151c` (spec directory `380-mg-380-named-versions`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-380 Named versions: Allow user to bookmark and name any revision. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Names persist and reference immutable content. Preserve existing functionality and approved Round 3 decisions."

**Design basis**: autocreator.md section 5 (full graph of immutable revisions, named versions, alternatives; user-selected
rotating backups plus named versions; no silent deletion of unique history). Builds on MG-377 (immutable revision
nodes with content hashes), MG-378 (attribution) and MG-379. ADR 0008: only the workspace service writes.

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker.

- Q: Where are names stored without a migration? → A: As append-only events (`version.named`, `version.unnamed`)
  whose subject is the workspace id, so one indexed lookup returns every naming decision in order; the active set is
  their fold. Each `version.named` records the version id and its content hash.
- Q: How are uniqueness conflicts decided between two writers? → A: Inside the single write transaction the active set
  is re-read before appending (same serialization as compare-and-commit), so the second writer is refused.
- Q: Who may name? → A: The person only (studio, command line). Assistants and system processes are refused; a later
  feature may let assistants suggest names for the person to accept.
- Q: How is "references immutable content" demonstrated? → A: Resolving re-reads the named version, checks its stored
  content hash equals the recorded one, and decodes it through the verified blob store; a test corrupts the named
  content and expects an error, and a restart test resolves the name after further edits.
- Q: Are names case-sensitive? → A: Displayed exactly as typed (trimmed); compared ignoring ASCII case for uniqueness
  and lookup.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - I can bookmark a version with a name (Priority: P1)

A musician who likes the current state of a song ("Chorus idea that works", "Sent to band 1 Dec") gives that version a
name. Later - after more edits, undos, alternatives or a restart - the name still leads to exactly that content.

**Why this priority**: The acceptance criterion: names persist and reference immutable content.

**Independent Test**: Name a version, make further edits, restart, resolve the name and compare the content hash with
the one recorded when it was named.

**Acceptance Scenarios**:

1. **Given** any retained version (head or older, any branch), **When** the person names it, **Then** the name is
   listed with that version, its content identity, the author and the time.
2. **Given** a named version and later edits, **When** the name is resolved after a restart, **Then** the content is
   byte-for-byte the named content.
3. **Given** several names, **When** they are listed, **Then** each appears once with its version, in naming order.

---

### User Story 2 - Names never silently change meaning (Priority: P1)

A name always means the content it was given to. Naming a different version with a name that is already in use is
refused; to move a name the person removes it and names the other version, and both steps stay in the history.

**Independent Test**: Reuse an active name for another version: refused. Remove then rename: allowed, and the history
records both events.

**Acceptance Scenarios**:

1. **Given** an active name, **When** it is given to another version (also when it differs only in letter case or
   surrounding spaces), **Then** it is refused and the existing name is unchanged.
2. **Given** a removed name, **When** it is listed, **Then** it is absent, but the version it named still exists.

---

### User Story 3 - Invalid or unauthorized naming is refused (Priority: P2)

Empty, over-long, invisible-character or malformed names, unknown versions, read-only workspaces and assistants are
refused with clear reasons, and nothing is stored.

### Edge Cases

- Two names for the same version: allowed (two bookmarks).
- A name containing spaces, punctuation or non-English letters: allowed (labels, not file names).
- A damaged workspace where the named content no longer matches: resolving reports the damage, never other content.
- Removing a name that does not exist: refused.
- Very many names: listing is ordered and bounded by what exists.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The person MUST be able to name any retained version; the record MUST store the name, the version, its
  content identity, the author and the time, in the same save as the naming event.
- **FR-002**: Names MUST persist across restarts and be listable and resolvable by name.
- **FR-003**: Resolving a name MUST return exactly the named content and MUST verify the stored content identity;
  a mismatch is an error, never a fallback.
- **FR-004**: Active names MUST be unique ignoring ASCII letter case and surrounding spaces; giving an active name to
  another version MUST be refused (no silent move).
- **FR-005**: Removing a name MUST be an explicit, recorded action of the person; it never deletes the version.
- **FR-006**: A name MUST be 1..128 bytes of valid UTF-8 after trimming surrounding spaces, without control
  characters.
- **FR-007**: Only the person may name or remove names; assistants and read-only workspaces are refused.

### Non-functional Requirements

- **NFR-001**: Qt-free, network-free; no schema migration.
- **NFR-002**: Listing and resolving read one consistent snapshot through one indexed lookup.

### Non-goals

- UI for naming (later studio features); renaming as a single action (remove then name); tags on branches.
- Shared JSON commands (the command list is pinned by existing tests).

### Error states

- `ws.version.name` invalid name; `ws.version.exists` name in use; `ws.version.unknown` no such active name;
  `ws.version.content` recorded content identity differs; `ws.service.revision`, `ws.service.read_only`,
  `ws.service.not_permitted`.

### Data ownership

The workspace database owns names as append-only naming events; the service is the only writer.

### Key Entities

- **Named version**: name, version, content identity, author, time.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of names resolve to their exact recorded content after further edits and a restart.
- **SC-002**: 100% of attempts to reuse an active name (any case/space variant) are refused with no change.
- **SC-003**: 100% of invalid, unauthorized and read-only attempts are refused with nothing stored.
- **SC-004**: A deliberately damaged named version is reported in 100% of trials, never resolved to other content.

## Assumptions

- Names are recorded as append-only events keyed by the workspace (one indexed lookup lists them); a removal is a
  later event, so history keeps every naming decision.
