# Feature Specification: A long workspace keeps every plan readable (MG-4169)

**Feature Branch**: `fix/recheck-rest-1`

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-4169 — A long workspace keeps every plan readable. Dependency MG-452 (plan editing). foldPlans reads the newest 100,000 events of every kind and filters for plan events afterwards. Past that number a later plan revision is folded without its first one: every plan operation and the plan list fail with orch.plan.record, or a plan drops out of the list. The records stay in the store. AC-1: with more than 100,000 other events every plan is listed and can be edited [planted: the present read] | AC-2: if the events cannot all be read, the message says so and no plan is left out without a word | AC-3: small workspaces give the same result as today."

**Source**: random re-check of MG-452 (C:/GIT/MidiGenesis-tmp/rechecks/MG-452.md, gap 1), 2026-12-22.

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is a reversible lead default, not an owner approval.

- Q: Should the plan history read keep any upper limit on the number of records it reads? → A: No limit on the workspace's own records; a limit is what cut plans off. Only records of the workspace's subject are read, and only plan records are folded.
- Q: When the history cannot be read, may the editor show the plans it did read? → A: No. The operation fails as a whole with `orch.plan.history_unreadable`; a partial list is never shown (AC-2).
- Q: Where does the plan editor show that error? → A: In its status line, in place of the plan list, which stays empty.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Plans stay listed and editable in a long-lived song (Priority: P1)

A musician keeps one song workspace for months. Sessions, tasks, judges and audits add many records to it; one day
there are more than 100,000 other records. They open the plan editor: every plan they ever saved is still listed with
its status, and they can open, edit, save, reject, branch and start any of them exactly as before.

**Why this priority**: today the plan list and every plan operation stop working past that number (AC-1), although
nothing was lost.

**Independent Test**: in the studio plan editor (offscreen), save a plan, add 100,001 unrelated records to the
workspace, then list, open and save the plan again from the panel; the plan is listed with two revisions.

**Acceptance Scenarios**:

1. **Given** a workspace with one saved plan followed by more than 100,000 other records, **When** the plan editor lists
   the plans, **Then** the plan is listed with its name, status and revisions.
2. **Given** the same workspace, **When** the person edits the plan and saves it, **Then** the save is accepted as the
   plan's next revision and nothing else changes.
3. **Given** a plan whose decision (rejection or start) is older than the newest 100,000 records, **When** the plans are
   listed, **Then** the plan shows that decision (rejected or started).

---

### User Story 2 - An unreadable history is named, never shortened (Priority: P1)

When the workspace cannot give the plan editor its plan history (the store refuses the read, or a plan record is
unreadable), the editor says so in words and lists nothing partial: no plan is left out without a word.

**Why this priority**: AC-2; a silently shortened list would hide plans the person made.

**Independent Test**: a store that refuses the history read makes list, load and save fail with a named code and a
message that says the plan history could not be read; no plan list is shown as if it were complete.

**Acceptance Scenarios**:

1. **Given** a store that refuses the read of the plan history, **When** the plans are listed, **Then** the result is the
   error `orch.plan.history_unreadable` whose message says the plan history could not be read and gives the store's
   reason; the panel shows that message and no plan rows.
2. **Given** a plan record that cannot be parsed, **When** the plans are listed, **Then** the error stays
   `orch.plan.record` naming the record, as today.

---

### User Story 3 - Small workspaces behave as today (Priority: P2)

Every workspace with fewer records than the old window gives exactly the same plans, revisions, decisions, statuses,
hashes and errors as before this change (AC-3).

**Independent Test**: the existing MG-452 core and panel checks pass unchanged.

### Edge Cases

- Plan records sit beside many other records with the same subject (the workspace id): only plan revisions and plan
  decisions are folded, in the order they were written.
- A plan record with another subject (another workspace in the same store) is never folded.
- A workspace with no plan records lists no plans and no error.
- The store keeps every record; nothing is deleted, rewritten or migrated.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The plan history MUST be read from all records of the workspace's own subject, in the order they were
  written, with no cap that can cut off a plan's earlier records.
- **FR-002**: Listing, loading, saving, rejecting, branching and starting MUST give the same results for a plan whatever
  the number of other records in the workspace.
- **FR-003**: When the plan history cannot be read, every plan operation MUST fail with `orch.plan.history_unreadable`,
  a message that says the plan history could not be read and the store's reason; no partial list is returned and nothing is written.
- **FR-004**: An unreadable plan record MUST keep failing with `orch.plan.record` naming the record (unchanged).
- **FR-005**: For workspaces under the old window, plans, revisions, decisions, statuses, hashes and error codes MUST be
  identical to before (no stored format change, no migration).
- **FR-006**: The studio plan editor MUST show the error message of FR-003 in its status line, with an empty plan list.

### Key Entities

- **Plan history**: the plan revision and plan decision records whose subject is the workspace id, oldest first.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With 100,001 other records after a saved plan, 100% of plans are listed with all their revisions and
  decisions, and a save from the plan editor succeeds.
- **SC-002**: With the history read refused, 0 plan rows are shown and the message names the unreadable history.
- **SC-003**: The existing plan editing checks give identical results (0 differences).
- **SC-004**: The test of SC-001 fails when the old capped read is planted back.

## Assumptions

- The store already offers a read of all records of one subject, oldest first, used by other features (no schema
  change).
- Listing 100,000+ unrelated records once per plan operation is acceptable; the plan records are filtered while
  reading.
- No provider, network or music data is touched.
