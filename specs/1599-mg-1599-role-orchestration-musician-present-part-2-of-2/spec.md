# Feature Specification: Role screen facts before a run (MG-1599)

**Feature Branch**: `feat/w1-g025-roles`

**Created**: 2026-12-18

**Status**: Draft

**Input**: Ledger row MG-1599 (CAP-0219), four acceptance rows: AC-1 one effective role pitch range table (roles with an
override included); AC-2 the role tool set listed before the run starts; AC-3 a stored example output for every runnable
role and "none" for contract-only roles; AC-4 the task graph difference shown after a constraint change. Tests
`backlog.cap_0219.ac01_show_one_effective_role_pitch_range_`, `backlog.cap_0219.ac02_show_role_tool_set_before_run`,
`backlog.cap_0219.ac03_show_stored_example_output_role`, `backlog.cap_0219.ac04_show_task_graph_difference_after_con`.

## Clarifications

### Session 2026-12-18

- Q: Which "roles" does the pitch range table list? → A: The musical part roles of the song's tracks (lead, bass, pad and
  so on), plus every role the person gave an explicit range for, even when no track has that role yet.
- Q: Where does an effective range come from? → A: In order: the person's override (source "override"); else the range the
  song's low tuning gives (source "tuning"); else the usual range of the role and its instrument (source "usual").
- Q: Which tool set is listed before a run? → A: For each of the 20 roles the tools a provider may be offered in the
  session binding, or "tools off" when the person turned tools off; it is produced from the run settings before anything
  is sent.
- Q: Where is a role's example output stored? → A: In one stored table in the product, one example per runnable role
  (the 20 contracts' runnable roles); a contract-only role shows "none".
- Q: What is a "constraint change" for the task graph? → A: A change of the song's sections (count or bar ranges); the
  difference lists added tasks, removed tasks and tasks whose prerequisites changed, or says "No difference".

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See the role facts before a run (Priority: P1)

Before starting a role run the musician reads one table of effective pitch ranges per role, the tool set of every role,
and an example output of each runnable role.

**Acceptance Scenarios**:

1. **Given** a song with lead and bass tracks and an override for the pad role, **When** the table is produced, **Then** it
   has one row each for lead, bass and pad, the pad row says "override" with the given range.
2. **Given** run settings with tools on (or off), **When** the tool listing is produced, **Then** every role is listed with
   its tool names (or "tools off"), and the listing exists before any request.
3. **Given** the 20 roles, **When** example outputs are listed, **Then** every runnable role shows a non-empty stored
   example and every contract-only role shows "none".

### User Story 2 - See what a constraint change did to the task graph (Priority: P2)

**Acceptance Scenarios**:

1. **Given** a task graph for two sections, **When** the sections change to three, **Then** the difference lists the added
   tasks of the third section and the tasks whose prerequisites changed.
2. **Given** the same sections twice, **Then** the difference says "No difference".

### Edge Cases

- An override outside MIDI 0..127 or with low above high is refused (`orch.roles.range`).
- An unknown role in the tool listing is refused (`orch.roles.unknown`).
- A song with no tracks and no overrides gives an empty table with the line "No roles in this song".

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: One table MUST give, for each listed role, low and high MIDI notes and the source (override | tuning | usual).
- **FR-002**: The tool listing MUST name each role's tools in the session binding, or "tools off", from the run settings
  alone, before anything is sent.
- **FR-003**: Each runnable role MUST have a stored example output; contract-only roles show "none".
- **FR-004**: The task graph difference MUST list added tasks, removed tasks and tasks with changed prerequisites, in key
  order, or "No difference".
- **FR-005**: Every fact has a plain-text form the screens and tests use.

### Key Entities

- **Range row**: role, low, high, source. **Tool listing row**: role, tools or "tools off". **Example**: role, text or
  "none". **Graph difference**: added, removed, changed (key, prerequisites before, after).

## Success Criteria *(mandatory)*

- **SC-001**: In the AC-1 test, 3 of 3 expected roles are in the table and the overridden one shows "override".
- **SC-002**: 20 of 20 roles are in the tool listing; with tools off, 0 tools are named.
- **SC-003**: 100% of runnable roles show an example and 100% of contract-only roles show "none".
- **SC-004**: The difference for 2 -> 3 sections lists the 4 per-section tasks of the new section as added.

## Assumptions

- No provider is contacted; all facts come from stored data and the run settings.
- These facts are produced by one product module and shown as text; placing them on a studio screen is follow-up work.
