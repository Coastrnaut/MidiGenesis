# Feature Specification: MG-381 Branch creation

**Feature Branch**: `worktree-agent-a2bcd5c1937cd151c` (spec directory `381-mg-381-branch-creation`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-381 Branch creation: Create alternative from any retained revision without modifying source branch. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Original head unchanged; stable shared blobs. Preserve existing functionality and approved Round 3 decisions."

**Design basis**: autocreator.md section 5 (full graph of immutable revisions, named versions, alternatives and branch
heads; no history rewriting) and section 6 (collaborative and autonomous modes work on isolated draft branches).
Builds on MG-322 (existing `createBranch` from a branch head or revision id), MG-377 (graph, head-advance rule),
MG-379 (each branch starts with empty undo stacks at its fork) and MG-380 (named versions).

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker.

- Q: Is branch-name uniqueness case-sensitive? → A: No. Names are unique ignoring ASCII letter case ("Idea" and "idea"
  would be confusable alternatives); existing names are unaffected because none collide in practice and the rule only
  refuses new creations.
- Q: How is "stable shared blobs" demonstrated? → A: The test records the number, total size and verification result
  of all stored content items before and after each creation: unchanged count and size, and every item still
  verifies; the new branch's version is the very same stored version (same id and content hash).
- Q: How is "original head unchanged" demonstrated? → A: Every existing branch's head token, full history and undo
  state, plus the named-version list, are captured before and compared after each creation (from a version id, a named
  version and a branch head), including refused and failed creations.
- Q: Who may create alternatives? → A: As today: the person, and assistants for their own drafts (MG-329 workbench);
  only main is protected (one main, and agents never commit to it).
- Q: What if the source content cannot be verified? → A: Refused with the storage error; never branch from damaged
  content.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Try an alternative from any earlier version (Priority: P1)

A musician wants to explore "what if the bridge went the other way" starting from a version from yesterday, a named
version, or another branch's current state, without touching the song as it stands.

**Why this priority**: The acceptance criterion: original head unchanged.

**Independent Test**: Create alternatives from an older version, a named version and a branch head; the source
branches' heads, histories and undo states are unchanged, and each alternative starts with exactly the source content.

**Acceptance Scenarios**:

1. **Given** a retained version V on branch main, **When** the person creates an alternative from V, **Then** the new
   branch's head is V, main's head and history are unchanged, and the alternative's content equals V's.
2. **Given** a named version, **When** an alternative is created from the name, **Then** it starts at the named version.
3. **Given** a new alternative, **When** the person edits it, **Then** main is unaffected and the graph check is intact.

---

### User Story 2 - Alternatives share content instead of copying it (Priority: P1)

Creating an alternative stores no new content: the new branch refers to the same stored content as its source, and
that content stays byte-identical.

**Independent Test**: Count stored content items and record their identities before and after branch creation; they
are identical; the shared items still verify.

**Acceptance Scenarios**:

1. **Given** a workspace, **When** an alternative is created, **Then** no new content item is stored and every
   existing item is unchanged.

---

### User Story 3 - Unsafe or invalid creation is refused (Priority: P2)

A duplicate or invalid branch name, an unknown or damaged source version, a read-only workspace, or an attempt to
create a second main branch is refused and nothing changes.

### Edge Cases

- Alternative from the initial empty version: allowed.
- Alternative from a version on another alternative: allowed (alternatives of alternatives).
- Source version whose stored content is damaged: refused (never branch from content that cannot be verified).
- Name collision differing only in letter case: refused - branch names are unique ignoring ASCII case to avoid
  confusable alternatives (see Clarifications).
- An assistant creating a draft for its proposals: allowed as today (MG-329 workbench); the person's main is never
  touched.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: An alternative (or draft) MUST be creatable from any retained version (by id), any branch head (by
  name or id) or any named version.
- **FR-002**: Creation MUST NOT modify any existing branch head, version, name or stored content; it adds one branch
  record and one event in one save.
- **FR-003**: The new branch's head and fork point MUST be the source version; its content MUST equal the source
  content exactly, and the source content MUST verify before the branch is created.
- **FR-004**: No new content item may be stored by creation; the alternative shares the source's stored content.
- **FR-005**: The creation record MUST name the source version, its content identity and, when created from a branch
  or a named version, that source.
- **FR-006**: Branch names MUST be 1..128 bytes without control characters and unique ignoring ASCII letter case;
  kind main is refused.
- **FR-007**: A new branch MUST start with empty undo/redo stacks (MG-379) and an intact revision graph (MG-377).

### Non-functional Requirements

- **NFR-001**: Qt-free, network-free; no schema migration; existing callers keep working.

### Non-goals

- Branch switching (MG-382), diff (MG-383), merge (MG-384/385), deletion or archiving of branches, UI.

### Error states

- `ws.service.name` invalid or duplicate name; `ws.service.revision` unknown version; `ws.service.branch` unknown
  branch; `ws.version.unknown` unknown named version; `ws.blob.*`/`ws.envelope.*` damaged source content;
  `ws.service.kind` main; `ws.service.read_only`.

### Data ownership

The workspace database owns branches; the service is the only writer (ADR 0008).

### Key Entities

- **Alternative (branch)**: id, name, kind (draft/alternative), head, fork point, creation record (source version,
  content identity, source branch or name).

## Success Criteria *(mandatory)*

- **SC-001**: In 100% of creations, every pre-existing branch head token and history is unchanged.
- **SC-002**: In 100% of creations, the number and identities of stored content items are unchanged.
- **SC-003**: 100% of alternatives start with content identical to their source.
- **SC-004**: 100% of invalid, damaged-source, duplicate-name and read-only attempts are refused with nothing stored.

## Assumptions

- The existing `createBranch` keeps its signature; named versions use a new entry point so a branch name can never be
  mistaken for a version name.
