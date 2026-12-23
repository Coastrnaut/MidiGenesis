# Feature Specification: MG-2464 Extends MG-361 Role context

**Feature Branch**: `feat/spec-ahead-7` (spec folder `specs/2464-mg-2464-extends-mg-361-role-context`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2464 Extends MG-361 Role context (rule-8 addition to the passed MG-361). AC-1: trace a proposal tool call to the track it edited (applied-edit lineage to track, @ proposal-lineage) and report the missing operation in a role's tool set (@ role-tool-report). Test backlog.r8_191.ac01. AC-2: with two open songs in one project, a candidate belongs only to song A; song B's head and queue are unchanged; profile-level isolation is not sufficient. Test backlog.r8_191.ac02. Each test fails on a planted fault that reverts the MG-361 behaviour to its passed state."

**Dependency**: MG-361 (pass): role context, per-role tool sets and the role tool bridge that records staged proposals. Also uses MG-611 (role tool sets v2), MG-331 (song-workspace MCP tools) and MG-2802 (note origins). No unpassed predecessor.

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is a reversible lead default, not an owner approval.

- Q: Which bindings record lineage and missing operations: the MCP song-workspace binding only, or the composer session binding too? → A: Both. The workspace binding (role tool run) and the session binding (role tool session) record them the same way, so the report reads the same whichever path ran.
- Q: Where does the person see the missing operations? → A: In the role tool run's report output (JSON, per role), next to the staged proposals; no new screen in this feature (a studio panel would be a separate split for the studio window slot).
- Q: What identifies the bound song in AC-2? → A: The song workspace's own identity (its workspace id and its main-branch revision token family); a base token is accepted only when it was issued by the bound song's store.
- Q: Is the refused-call record persisted? → A: Only inside the run result and the task's existing durable record where one exists; nothing is persisted for an in-memory run.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A staged proposal names the tracks it edits (Priority: P1)

When a role's model calls a propose tool, the person reviewing the staged proposal sees which tracks the proposal changes, and which tool call made it. Today the staged proposal records the tool, the candidate, its branch, hash and base token, but not which tracks it touches, so a reviewer cannot tell a bass proposal from a drum proposal without opening it.

**Why this priority**: AC-1 of the ledger; lineage from a tool call to the edited track is the residual MG-361 left open.

**Independent Test**: With a scripted mock provider, a bass role reads the song and proposes a change to the "Bass" track only. The staged proposal lists exactly one edited track ("Bass", with its stable id), the tool call's position in the run (call index) and the tool name. A second proposal changing "Bass" and "Keys" lists both, in track order. A proposal that changes nothing lists no edited track and is marked as a no-op.

**Acceptance Scenarios**:

1. **Given** a proposal changing notes on one track, **When** it is staged, **Then** its lineage names that track's stable id and name, the propose tool and the call index, and nothing else.
2. **Given** a proposal that adds a new track, **When** it is staged, **Then** the new track is listed as added.
3. **Given** a stored run written before this feature (no lineage field), **When** it is read back, **Then** it reads with an empty lineage marked "not recorded" and no error.

---

### User Story 2 - A role's tool report names the operation it is missing (Priority: P1)

When a role's model needs an operation its tool set does not offer (for example the rhythm role asks for a harmony tool), the model's call is refused as an unknown tool, as today. In addition, the role tool report lists the refused name as a missing operation for that role, so the person can see which operations a role was denied. The report never adds the tool to the role's set: a change to a tool set stays a staged proposal for a person to approve.

**Why this priority**: AC-1 of the ledger (show missing operation, role tool set).

**Independent Test**: A scripted mock model of the rhythm role calls `harmony_progression` (not in its set) and then a tool name that exists nowhere. The report lists both as missing operations for the rhythm role, marks the first "in the registry, not in this role's set" and the second "unknown", and the role's offered tool list is unchanged before and after.

**Acceptance Scenarios**:

1. **Given** a refused call to a registry tool outside the role's set, **When** the report is produced, **Then** it names the tool, the role, the count of refused calls and the reason "not_in_role_set".
2. **Given** a refused call to an inadmissible tool (for example an export tool), **When** the report is produced, **Then** the reason is "inadmissible", and the report does not suggest adding it.
3. **Given** no refused calls, **When** the report is produced, **Then** the missing-operation list is empty.

---

### User Story 3 - Two open songs keep their candidates apart (Priority: P1)

A person has two songs open in one project. A role working on song A proposes a candidate. The candidate belongs to song A only: song B's main head, its revision token and its pending candidate queue are byte-identical before and after. Isolation is checked per song, not only per role profile: two runs of the same role profile on songs A and B never share staged proposals.

**Why this priority**: AC-2 of the ledger; two-open-songs project scoping is untested after MG-361.

**Independent Test**: Open songs A and B in one project. Run the same role profile against each with scripted mocks. The A run's proposal is staged on A only; B's head, token and candidate list are unchanged; each run's staged list holds only its own song's candidate; a propose call whose base token belongs to B, made in the A run, is refused.

**Acceptance Scenarios**:

1. **Given** songs A and B open, **When** a role proposes on A, **Then** B's head, token and candidate queue are unchanged.
2. **Given** one role profile used on both songs, **When** both runs finish, **Then** each run's staged proposals name only its own song.
3. **Given** an A run, **When** the model passes a base token of song B, **Then** the call is refused (song mismatch) and nothing is staged.

### Edge Cases

- A proposal edits only a locked track: the song workspace refuses it as today; nothing is staged and no lineage is written.
- The same missing tool is called many times: the report counts it once per name, with the call count, and keeps at most 32 names per role.
- A refused name longer than 64 characters or with characters outside the provider name alphabet is reported in a clipped, escaped form, never raw.
- Song B is closed while the A run is active: the A run is unaffected; B's stored state is unchanged.
- Under the statistics-only content scope (MG-1227), lineage names tracks only (no note content) and the report never names a note.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every staged proposal MUST record its lineage: the call index in the run, the propose tool, and each edited track (stable id, name, and whether it was changed, added or removed), in track order, computed by comparing the candidate with its base revision. A track counts as edited when its settings change, it is added or removed, or any of its notes is added, removed, changed or moved to or from it (a note-only change marks the track "changed").
- **FR-002**: A staged proposal that changes no track MUST be marked as a no-op with an empty track list.
- **FR-003**: The role tool run MUST record every refused tool call name for the role, with a reason: `not_in_role_set` (the name maps to an admissible registry tool outside the role's set), `inadmissible` (a registry tool that is never offered to roles), or `unknown` (no such tool).
- **FR-004**: The role tool report MUST list the missing operations per role (name, reason, refused-call count), at most 32 names per role, with names longer than 64 characters clipped and non-alphabet characters escaped.
- **FR-004a**: The workspace binding and the session binding MUST record lineage and missing operations the same way, and the report MUST be part of the run's JSON output per role.
- **FR-005**: Nothing in the report or the lineage MUST change a role's offered tool set; the set stays read, analyze or propose only, at most 20 tools per role, and any change to it is a staged proposal for a person.
- **FR-006**: A role tool run MUST be bound to one song. A propose call whose base token or revision does not belong to the bound song MUST be refused with `mcp.roletools.song_mismatch`, and nothing MUST be staged.
- **FR-007**: A run on song A MUST leave every other open song's main head, revision token and candidate queue byte-identical.
- **FR-008**: Two runs of the same role profile on different songs MUST keep separate staged proposal lists.
- **FR-009**: A stored run or report written before this feature MUST read back unchanged, with lineage "not recorded" and an empty missing-operation list; stored projects and songs replay unchanged.
- **FR-010**: Tests MUST use scripted mock providers only, with no provider call and no spend; mock results never count as real-model evidence. Nothing in this feature adds a provider call, a fallback or a switch.
- **FR-011**: Under the statistics-only content scope, lineage and the report MUST name tracks and tool names only, never note content.

### Key Entities

- **ProposalLineage**: call index, tool, list of edited tracks (stable id, name, change kind: changed, added, removed), no-op flag, recorded flag (false for old records).
- **MissingOperation**: role, tool name (clipped and escaped), reason (`not_in_role_set`, `inadmissible`, `unknown`), refused-call count.
- **Bound song**: the one song a role tool run may read and propose on, named by the song's workspace identity.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the fixture runs, 100% of staged proposals name exactly the tracks their candidate changes (no missing and no extra track).
- **SC-002**: On the fixture runs, every refused tool call appears in the report under the right role and reason; a run without refusals reports none.
- **SC-003**: With two songs open, song B's head, token and candidate queue are byte-identical after any number of song-A runs (checked over at least 3 runs).
- **SC-004**: Each acceptance test fails on its planted fault: lineage removed (AC-1 lineage), refused names dropped (AC-1 report), song binding ignored so a B token is accepted in an A run (AC-2).
- **SC-005**: Every stored fixture written before this feature reads back unchanged (0 differences in replayed songs).

## Assumptions

- "Project" means the set of song workspaces an MCP host or the studio has open at once; each song keeps its own workspace store, as today.
- Track changes are detected by comparing each track's notes and settings in the candidate with the base revision, the same comparison the version diff already uses.
- The 32-name cap and 64-character clip are reversible lead defaults sized to the 20-tool cap and provider name length.
- The missing-operation report is information for the person; it is never fed back to the model automatically (no auto-resend).
- No metric registry rows and no change to what the CHART reads.

## Notes

- Estimated size about 3 hours (three small additions to the MG-361 bridge); no split proposed. If implementation grows, split AC-2 (song binding) into its own id.
