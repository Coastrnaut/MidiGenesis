# Feature Specification: MG-318 Stable workspace identity

**Feature Branch**: `worktree-agent-abdf3ed4e67dba437` (spec directory `318-mg-318-stable-workspace-identity`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-318 Stable workspace identity: Define project UUID, branch ID, revision ID, task ID, candidate ID and durable timestamps. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: IDs survive rename, reopening, export/import and concurrent sessions. Qt-free types in include/midigenesis/workspace/. Divergence: ahead of MG-302..316 per autocreator.md section 7."

**Sequencing divergence**: Executed after MG-317 and ahead of the research phase MG-302..MG-316 (autocreator.md
section 7: shared storage and revision contracts first). No dependency on MG-302..MG-316 outputs. Design basis:
ADR R3-0001 (docs/round3/adr/0001-workspace.md), section "Identity, hashing and authorization".

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults chosen under the owner's standing instruction, not owner approvals.

- Q: Which text prefix does each ID kind use? → A: `wsp_` workspace/project, `brn_` branch, `rev_` revision, `ses_`
  session, `tsk_` task, `att_` attempt, `cnd_` candidate, `prp_` proposal, `dec_` decision, `evt_` event, `chk_`
  checkpoint; the prefix is part of the stored text, so kinds can never be confused in storage or logs.
- Q: How does a generator stay strictly increasing when the clock stalls or goes back? → A: RFC 9562 section 6.2
  style: if the new value is not greater than the last one, the last value's 74 random bits (rand_a + rand_b) are
  incremented by one, keeping its timestamp; overflow of those bits advances the timestamp by 1 ms.
- Q: Where is the project ID stamped in a v1 project file? → A: in score metadata under the key
  `workspace.projectId` with the full prefixed text; other metadata is untouched.
- Q: What does "reopening" mean for this feature without a database yet? → A: the identity record and every ID
  survive serialization to canonical JSON text and parsing back in a fresh process-independent value (byte-identical
  text); database reopen tests arrive with the adapter (MG-323).
- Q: What randomness does the default generator use? → A: the standard library's non-deterministic device (backed by
  the operating system's cryptographic generator on MSVC); a thrown exception from it becomes the typed error
  `ws.id.random_unavailable`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - My song keeps its identity when I rename or move it (Priority: P1)

A musician renames a song, moves its folder, exports it and imports it on another computer. History, branches,
tasks and candidates still refer to the same song, because the song's identity was minted once and never derived
from its title or location.

**Why this priority**: Every later workspace record (revisions, branches, tasks, candidates) points at these
identities; if they changed with names or paths, history would silently fork or break.

**Independent Test**: Mint a project identity, rename the project, serialize it, reparse it, export a score with the
identity stamped, reimport it: the identity is byte-identical in every step and differs from the identity of a
freshly created project with the same title.

**Acceptance Scenarios**:

1. **Given** a project identity, **When** the project title changes, **Then** the project ID is unchanged.
2. **Given** a score exported to the v1 project format with its project ID stamped, **When** it is imported, **Then**
   the same project ID is recovered; a score without a stamp yields "no identity" rather than a new invented one.
3. **Given** two projects created with the same title at the same moment, **When** their IDs are compared, **Then**
   they differ.

---

### User Story 2 - Concurrent sessions never collide (Priority: P1)

Several composer sessions, agent tasks and candidates are created at the same time in one workspace. Every created
ID is unique and every ID kind is distinguishable, so a task ID can never be mistaken for a candidate ID.

**Why this priority**: Concurrent sessions and parallel agent tasks are part of Round 3; collisions would corrupt
history.

**Independent Test**: 8 threads mint 25,000 IDs each; zero duplicates; IDs of different kinds cannot be passed where
another kind is expected (compile-time type separation) and parsing an ID with the wrong kind prefix is refused.

**Acceptance Scenarios**:

1. **Given** 200,000 IDs minted across 8 threads, **When** collected, **Then** all are distinct and valid.
2. **Given** an ID text of one kind, **When** parsed as another kind, **Then** it is refused with a typed error.

---

### User Story 3 - Times mean the same thing everywhere (Priority: P2)

A revision created in one time zone shows the same moment when the workspace is opened elsewhere; times are stored
in UTC with millisecond precision and print in one fixed text form.

**Independent Test**: Format and parse round-trip of UTC timestamps, including leap-year dates, epoch, year 9999 and
rejection of non-UTC offsets, out-of-range fields and malformed text.

**Acceptance Scenarios**:

1. **Given** a timestamp, **When** printed and parsed, **Then** the value is identical.
2. **Given** a text with a local offset (e.g. "+02:00") or an invalid date (February 30), **When** parsed, **Then** it
   is refused.

### Edge Cases

- Uppercase input text is accepted and normalised to lowercase; the nil and max UUIDs, wrong version or variant bits,
  missing or extra hyphens and non-hex characters are refused.
- The clock goes backwards between two mints: IDs remain unique and the per-generator ordering never decreases.
- The random source fails: minting reports a typed error instead of producing a weak ID.
- An ID is presented as proof of access: never accepted as authorization (ADR R3-0001).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST provide distinct identity kinds for workspace/project, branch, revision, session, task,
  attempt, candidate, proposal, decision, event and checkpoint.
- **FR-002**: Every ID MUST be a 128-bit RFC 9562 version-7 UUID, printed in canonical lowercase 8-4-4-4-12 form with
  a kind prefix (see Clarifications, e.g. `wsp_`, `rev_`), and minted once; it MUST NOT be derived from a name, title, path or content.
- **FR-003**: Parsing MUST accept upper- or lowercase hex, normalise to lowercase and refuse: wrong length or hyphen
  positions, non-hex characters, nil/max values, version other than 7, variant other than RFC 9562, and a prefix of
  another kind; refusals carry stable error codes.
- **FR-004**: Minting MUST be safe from many threads at once; within one generator, IDs MUST be strictly increasing
  in their binary order even when the clock stalls or goes backwards.
- **FR-005**: Minting MUST use an injectable clock and randomness source (deterministic tests); the default source
  MUST be the operating system's random generator and a failure MUST produce a typed error.
- **FR-006**: Durable timestamps MUST be UTC milliseconds since the Unix epoch, printed as
  `YYYY-MM-DDTHH:MM:SS.mmmZ`, parseable back to the identical value, range 1970-01-01 to 9999-12-31; other offsets,
  impossible dates and malformed text MUST be refused.
- **FR-007**: A project identity record (project ID, created-at timestamp, display title) MUST serialize to and from
  canonical JSON; renaming changes only the title.
- **FR-008**: A project ID MUST be stampable into and readable from a score's metadata so that v1 project-file
  export/import preserves it; absence is reported as absent, a malformed stamp as an error.
- **FR-009**: IDs MUST be totally ordered and hashable for use as map keys; equality is exact binary equality.
- **FR-010**: The types MUST be part of the Qt-free, network-free core and build and test in the core-only preset.

### Key Entities

- **Typed ID**: kind + 16 bytes; text form `<prefix>_<uuid>`.
- **UTC timestamp**: signed 64-bit milliseconds since 1970-01-01T00:00:00.000Z.
- **Project identity**: project ID, created-at, title.
- **ID generator**: clock + randomness source + monotonic state.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 duplicates among 200,000 IDs minted concurrently by 8 threads.
- **SC-002**: 100% of identity values survive rename, serialization round trip and v1 export/import unchanged.
- **SC-003**: 100% of the malformed inputs in the test table are refused with the specified error code.
- **SC-004**: The identity tests pass in both the full and the core-only build.

## Assumptions

- Version 7 is chosen over version 4 for index locality and creation-order readability; it never implies authority.
- Archive import (portable `.mgarchive`) is a later feature; this feature proves preservation through the existing v1
  project export/import and through JSON round trips.
- No user interface in this feature.
