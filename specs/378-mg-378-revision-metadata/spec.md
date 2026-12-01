# Feature Specification: MG-378 Revision metadata

**Feature Branch**: `worktree-agent-a2bcd5c1937cd151c` (spec directory `378-mg-378-revision-metadata`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-378 Revision metadata: Record author type, role, provider/model, operation, base/result hash, scope and rationale. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Every accepted change traceable without raw transcript. Preserve existing functionality and approved Round 3 decisions."

**Design basis**: autocreator.md section 5 (save validated candidates, role decisions and minimal usage/provenance
independent of optional provider transcripts; transcripts off by default; no API key, account e-mail or personal path
in exports or logs) and section 6 (each task records role, provider profile and model, base revision and result hashes;
"do not expose purported private reasoning; show concise rationale"). Builds on MG-377 (revision graph), MG-322
(service commit path, `revision.committed` event), MG-483 (opaque provider profile ids) and MG-490 (transcript-free
audit). ADR 0008: only the service writes version records.

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker.

- Q: Where is the metadata stored without a schema migration? → A: In the payload of the existing append-only
  `revision.committed` event that the service already writes in the same transaction as the version; the version
  record keeps author label, rationale (reason) and scope; base and result hashes are recorded explicitly and
  cross-checked against the version record and its first parent on read.
- Q: Who may attach provider details? → A: Agent proposals (`agent_patch`) and the person's approvals (the provider of
  the approved content); every other operation is refused with provider details (`ws.service.provider`).
- Q: What does reading show for versions saved before this feature? → A: Metadata derived from the version record and
  the operation recorded in the commit event at the time (or `create` for the initial version), flagged `recorded =
  false`, provider unknown; nothing is rewritten.
- Q: How is "traceable without a raw transcript" demonstrated? → A: A test enables nothing transcript-related, commits
  every operation kind, and reads metadata for every version of the graph; each has author type, operation, base and
  result hashes; a sentinel string placed only in an (unstored) provider prompt never appears in any stored metadata.
- Q: Are new shared commands (CLI/MCP) added? → A: No; the command list is pinned by existing tests. The service API is
  the contract; front ends can add commands later.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - I can see who and what produced every version (Priority: P1)

A musician reviewing the history of a song wants each version to say who made it (the person, an assistant role or the
system), what kind of operation it was (edit, lock change, compile, undo, redo, restore, agent proposal, merge,
approval, constraint edit, workspace creation), what it was based on, what it produced, its scope and the short reason
given - without needing any provider conversation.

**Why this priority**: The acceptance criterion: every accepted change is traceable without a raw transcript.

**Independent Test**: Commit one version of every operation kind, by the person and by an agent on a draft branch;
read each version's metadata and compare with a hand-written expectation table.

**Acceptance Scenarios**:

1. **Given** a version committed by the person as a manual edit, **When** its metadata is read, **Then** it shows author
   type person, no role, operation manual_edit, the base version and its content hash, the result content hash, scope
   and rationale exactly as submitted.
2. **Given** a version proposed by an agent role through a provider profile and model on a draft branch, **When** its
   metadata is read, **Then** it shows author type agent, the role, operation agent_patch and the provider profile id
   and model label; no transcript, prompt or credential is part of it.
3. **Given** the initial version of a workspace, **When** its metadata is read, **Then** it shows author type system and
   operation create, with no base.
4. **Given** a merge, **When** its metadata is read, **Then** the merged versions are listed after the base.

---

### User Story 2 - Metadata cannot drift from the version (Priority: P1)

The metadata is written in the same save as the version and is checked against the version record when read; if the
two disagree (damage), reading reports it instead of showing wrong attribution.

**Independent Test**: Read metadata of every version in a fixture; all agree. A damaged metadata record is reported.

**Acceptance Scenarios**:

1. **Given** any version, **When** metadata is read, **Then** the author, base and result agree with the stored
   version record, or an explicit error is returned.
2. **Given** a failed save, **When** history is read, **Then** neither a version nor its metadata exists.

---

### User Story 3 - Only safe provider details are accepted (Priority: P2)

Provider details are labels only: an opaque profile id and a model label. A change that tries to attach provider
details where they make no sense (a person's manual edit) or with unsafe text (control characters, over-long values,
key-shaped or e-mail-shaped strings) is refused before anything is stored.

**Independent Test**: Submit changes with each invalid provider detail; all refused, head unchanged.

**Acceptance Scenarios**:

1. **Given** a manual edit with a provider attached, **When** committed, **Then** it is refused.
2. **Given** an agent change whose model label contains an e-mail-like or key-like value, **When** committed, **Then**
   it is refused and nothing is stored.

### Edge Cases

- Versions saved before this feature: metadata is derived from the version record and the operation recorded with it
  at the time, marked as derived; provider unknown.
- The initial version has no commit event of its own: operation create, author system.
- Approval of an agent's candidate: author is the person, operation approval; the provider of the approved content may
  be recorded as the source.
- Restore, undo and redo record the restored target version.
- Unknown version id: refused with a clear error.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every new version MUST durably record, in the same save: author type (person, agent, system), role (agents
  only), operation, base version and its content hash, result content hash, additional merge parents, scope, rationale,
  provider profile id and model label when supplied, and the restored target for restore/undo/redo.
- **FR-002**: Reading a version's metadata MUST return those fields for any retained version, including the initial
  version (operation create) and versions saved before this feature (marked derived, provider unknown).
- **FR-003**: Reading MUST cross-check the recorded metadata with the version record (author label, branch, base
  version, result hash) and report a mismatch as an error instead of returning it.
- **FR-004**: Provider details MUST be accepted only for agent proposals and person approvals; each value MUST be a
  bounded label (profile id 1..64 of letters, digits and `._:-`; model 1..128 printable ASCII characters without spaces,
  `@`, backslash or control characters; neither starting with a key-like prefix) or the change is refused.
- **FR-005**: No metadata field may contain a transcript, prompt, credential, account e-mail or file path; the rationale
  is the existing bounded reason text (<= 2000 bytes) supplied by the caller.
- **FR-006**: Existing commit, restore, merge and branch behaviour and existing callers MUST be unchanged (provider
  details are optional).

### Non-functional Requirements

- **NFR-001**: Qt-free and network-free; no schema migration (metadata lives in the existing append-only event record
  of each commit).
- **NFR-002**: Metadata reads use one consistent snapshot and one indexed lookup per version.

### Non-goals

- History UI (later version features); provider transcripts (MG-491/MG-492); cost/usage per version (MG-485 ledger).
- Shared JSON commands for metadata (the command list is pinned by existing tests; a later feature may add them).

### Error states

- `ws.service.provider` invalid or misplaced provider details (nothing stored).
- `ws.service.revision` unknown version; `ws.service.metadata` recorded metadata disagrees with the version record or
  a version has more than one commit record.
- `ws.service.restore` a restored-target reference on a non-restore change or with content differing from the target.

### Data ownership

The workspace database owns metadata as part of each version's commit event; the service is the only writer.

### Key Entities

- **Revision metadata**: revision, sequence, branch, author type, role, author label, operation, base revision, base
  hash, result hash, merge parents, restored target, scope, rationale, provider (profile, model), created time,
  recorded/derived flag.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of versions in the all-operations fixture return metadata equal to the expectation table.
- **SC-002**: 100% of retained versions (including the initial one and versions written before this feature) return
  attributable metadata (author type and operation known).
- **SC-003**: 100% of invalid provider submissions are refused with no new version.
- **SC-004**: 0 metadata records contain the fixture's sentinel transcript, key-like or e-mail-like text.

## Assumptions

- Provider profile ids are the opaque MG-483 ids; model labels are display labels.
- Existing agent paths (workbench, composer, MCP) do not yet pass provider details; their versions show provider
  unknown until those paths are wired (documented limitation).
