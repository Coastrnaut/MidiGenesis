# Feature Specification: Role task and proposal commands

**Feature Branch**: `feat/mg-688-872-keys-roles-probes`

**Created**: 2026-12-06

**Status**: Draft

**Input**: User description: "MG-688 (R6-065). Role task and proposal commands: `studio role list|show|run <role> --task ...` and `studio proposals list|show|accept|reject`. Role tasks run with the role's curated propose-only tool subset on the in-process mock or replay provider only; every role output is a staged proposal and only `proposals accept <id> --base <revision>` commits it, with lock and stale-revision checks; `--events` prints tool-loop events as JSON lines. Tests: core.r6_studio_role_run, core.r6_studio_proposal_accept, cli.r6_studio_roles."

## Context

Theme T15 (scriptable studio CLI for experiments); informs paper reasons C04-R1, C05-R4 and C07-R3 (moves no claim reason). Role tasks and approvals become scriptable with the same staging and checks as the studio, and their traces are machine-readable (basis: Yang et al. 2024, arXiv:2405.15793: agents act through explicit commands with feedback rather than free-form edits). Critique commands are split out into R6-209 (MG-731).

## Clarifications

### Session 2026-12-06

- Q: Which providers may tests call? → A: Only the in-process mock (R6-032 authored replies) and replay providers; zero outbound connections; a provider failure exits 10 and never falls back silently.
- Q: Which exit codes? → A: Only the R6-061 table (0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10); a check that completes exits 0 with its verdict in `result.outcome`; no command defines its own numbers.
- Q: Which roles? → A: The existing 20 role profiles; no new role.
- Q: Which tools may a role use? → A: Its unchanged curated subset (at most 20 strict, propose-only tools).
- Q: Does this feature contact a provider or change offline behaviour? → A: No; offline only, 0 outbound connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - List and inspect the role profiles (Priority: P1)

An experiment runner lists every role the studio offers and inspects one role: its purpose, its curated tool subset and the class of each tool (read, analyze, propose).

**Why this priority**: Every scripted role run starts by choosing a role; the list is also the proof that the CLI offers the same 20 roles as the studio.

**Independent Test**: `cli.r6_studio_roles` (list and show through `midigenesis_ws`) and `core.r6_studio_role_run` (in process).

**Acceptance Scenarios**:

1. **Given** any song, **When** `studio role list --json` runs, **Then** it exits 0 and lists all 20 role profiles with id, name and tool count.
2. **Given** a role id, **When** `studio role show <role> --json` runs, **Then** it exits 0 with the role's tools, each with its class; no tool of the subset changes the song directly (only `propose` stages a candidate).
3. **Given** an unknown role, **When** `studio role show nosuch` runs, **Then** it exits 2 (`studio.usage.role`).

---

### User Story 2 - Run a role task that yields a staged proposal (Priority: P1)

The runner gives a role a task on a song with the in-process mock (or a recorded replay) provider. The role uses its tools; every change it makes is a staged proposal; the song's main line is unchanged.

**Why this priority**: The core claim of the feature: a role output never commits by itself.

**Independent Test**: `core.r6_studio_role_run`.

**Acceptance Scenarios**:

1. **Given** a song and a mock script whose replies call the propose tool, **When** `studio role run <role> --task "..." --provider mock:<script> --project DIR --json` runs, **Then** it exits 0, `result.proposals` lists the staged proposal (id, role, task, base revision, content hash), and the head revision of the main branch is unchanged.
2. **Given** `--events`, **When** the role runs, **Then** standard error carries one JSON line per tool-loop event (iteration, tool, executed, is_error, note) and stdout still holds exactly one envelope.
3. **Given** the offline default (no `--provider`), **When** `studio role run` runs, **Then** it exits 7 (`studio.role.provider_required`) and nothing is contacted; it never falls back silently.
4. **Given** a provider whose call fails, **When** the role runs, **Then** it exits 10 (provider failure) and stages nothing new; nothing is resent.
5. **Given** a role reply that calls a tool outside the role's subset, **When** the loop runs, **Then** the call is refused inside the loop (`unknown tool`) and nothing changes.

---

### User Story 3 - Review, accept or reject a proposal (Priority: P1)

The runner lists staged proposals, shows one, and either accepts it against an explicit base revision (the only path that commits) or rejects it (a recorded decision).

**Why this priority**: Approval must carry the studio's lock and stale-revision checks; a bypass would make scripted runs unsafe.

**Independent Test**: `core.r6_studio_proposal_accept`.

**Acceptance Scenarios**:

1. **Given** a staged proposal, **When** `studio proposals list --json` runs, **Then** it lists it with state `staged`; `proposals show <id>` gives role, task, base, content hash and the changed tracks.
2. **Given** the proposal and the current main head as `--base`, **When** `proposals accept <id> --base <revision>` runs, **Then** it exits 0, main has one new revision whose content equals the proposal, and the proposal state is `accepted`.
3. **Given** a base that is no longer the main head, **When** accept runs, **Then** it exits 7 (`ws.service.stale`) and nothing changes.
4. **Given** a lock on material the proposal changes, **When** accept runs, **Then** it exits 7 (`ws.service.locked`) and the message names the lock; nothing changes.
5. **Given** a staged proposal, **When** `proposals reject <id> --reason "..."` runs, **Then** it exits 0, the state is `rejected`, main is unchanged, and a later accept of it exits 7 (`studio.proposals.not_staged`).
6. **Given** accept without `--base`, **When** it runs, **Then** it exits 2 (`studio.usage.base`); one proposal per call (no bulk accept).

### Edge Cases

- An unknown proposal id: exit 2 (`studio.usage.proposal`).
- Accept or reject of an already decided proposal: exit 7 (`studio.proposals.not_staged`).
- A `--dry-run` accept runs every check and commits nothing.
- A role run on a song opened with `--input` (in memory): allowed; proposals live only for that run (reported, not stored).
- A mock script with more tool turns than the role's call limit: the loop stops at the limit (`tool.loop_limit`), exit 10, nothing extra staged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio role list|show|run` and `studio proposals list|show|accept|reject` MUST be registered studio commands with catalog records and `mg.studio.cli/1` envelopes; exit codes only from the R6-061 table.
- **FR-002**: `role list` MUST list exactly the 20 existing role profiles (no new role); `role show` MUST list the role's existing curated tool subset (at most 20 strict, propose-only tools) with each tool's class.
- **FR-003**: `role run` MUST use only the in-process mock or replay provider selected with `--provider`; without it MUST exit 7 (`studio.role.provider_required`); MUST never contact a network provider and never fall back silently; a provider failure exits 10.
- **FR-004**: A role run MUST stage every change as a proposal (a candidate on a draft branch) and MUST NOT change the main branch.
- **FR-005**: `proposals accept <id> --base <revision>` MUST be the only command of this feature that commits a proposal; it MUST refuse a stale base (exit 7) and a change to locked material (exit 7, the lock named), and accept exactly one proposal per call.
- **FR-006**: `proposals reject <id>` MUST record a decision and leave the song unchanged; a decided proposal MUST NOT be accepted or rejected again (exit 7).
- **FR-007**: `--events` MUST print each tool-loop event as one JSON line on standard error; standard output keeps one envelope.
- **FR-008**: Proposal records (staged, accepted, rejected with time, role, task, base and hash) MUST be durable in the song workspace for `--project` songs.
- **FR-009**: Every new command MUST be listed in the command catalog, the studio action audit coverage map and the regenerated catalog documents.

### Key Entities

- **Role profile**: one of the 20 existing roles: id, name, curated tool subset.
- **Proposal**: a staged candidate from a role run: id, role, task text, base revision, candidate revision, content hash, state (staged, accepted, rejected), decision time and reason.
- **Tool-loop event**: iteration, tool name, executed, error flag, note.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 20 of 20 role profiles are listed.
- **SC-002**: In every scripted role run, the main branch head is unchanged after the run (0 commits without accept).
- **SC-003**: 100% of accepts on a stale base and on locked material exit 7 and change nothing.
- **SC-004**: Provider calls equal requests started (0 automatic resends), 0 outbound connections, 0 USD.
- **SC-005**: The three named tests pass.

## Assumptions

- Bulk accept: no; one proposal per accept call, so every acceptance is an explicit, recorded person action.
- Tests use the in-process mock (R6-032 authored replies, generated per run from the test song) and replay providers only.
- The role's tool subset and call limits are the existing ones (MG-361/MG-611); this feature changes neither.
- Privacy: proposal records and `--events` lines hold role, task text, tool names, revision ids and hashes only; never provider transcripts, prompts beyond the task, or credentials. Nothing is resent automatically and the provider is never switched.
