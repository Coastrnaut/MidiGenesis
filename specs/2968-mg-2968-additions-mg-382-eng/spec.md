# Feature Specification: MG-2968 Switching the view changes branch without a new version (additions to MG-382)

**Feature Branch**: `feat/r7-g027-song` (spec directory `2968-mg-2968-additions-mg-382-eng`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2968: additions to passed MG-382 Branch switch from the full review (r8_covered
R-IDEA-6230): persistent undo across sessions, three-way merge with conflict table, restore as new version, history
search, promotion and storage cleanup preview, which MG-382 did not cover; prove them around view switches on real
workspace files across closing and reopening."

**Design basis**: MG-382 (passed, `specs/382-mg-382-branch-switch`, not edited) makes the active branch view state: a
switch writes nothing to the history. Its check runs one round trip in memory. The capabilities named by the full
review already exist in passed features: durable undo/redo per branch head (MG-379), three-way merge and its conflict
table (MG-384, MG-385), restore as a new version (MG-386), history search (MG-387), candidate promotion (MG-388) and
the history storage budget with its cleanup preview (MG-389). This feature adds the missing proof that they keep working
on the right branch across view switches and across sessions; no product behaviour changes.

## Clarifications

### Session 2026-12-22

Autonomous run: documented reversible defaults under the owner's standing instruction (decisions 311 and 323), not
owner approvals.

- Q: How does the test show that it would catch a switch that writes a version? → A: The same program runs a planted
  "switch" that commits the target's head content as a new version on a separate workspace file built the same way and requires
  its record counter to report the changed version count; the real switch must report no change.
- Q: Which versions may a cleanup preview be asked about? → A: Every assistant candidate the history budget lists as
  eligible; the check requires that the plan names no version a person's branch contains and that the preview writes
  nothing. When none is eligible, the refused preview must also write nothing.
- Q: Does the feature need a studio window test as well? → A: No. The studio's switch calls the same product path
  (MG-382); this feature proves the history side on files. A GUI test stays with MG-382's existing coverage.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Switching branches never creates a version, even across sessions (Priority: P1)

A musician works on the main song and on an alternative, closes the studio, opens it again the next day and switches
between the two views several times. Switching only changes what is shown: no version, head move, name, history event,
checkpoint or work record is added, and each branch's undo and redo steps are exactly as they were.

**Why this priority**: If a switch wrote a version, the history would fill with empty steps and undo would walk through
them; if undo state were lost on reopening, the musician could not step back after a restart.

**Independent Test**: Count every stored record kind before and after a series of switches, before and after closing
and reopening; compare each branch's undo/redo state; undo once on each branch after reopening.

**Acceptance Scenarios**:

1. **Given** a workspace with work on main and on an alternative, closed and reopened, **When** the view switches
   main -> alternative -> main -> alternative, **Then** the counts of versions, branches, names, events, checkpoints,
   sessions, tasks, candidates, proposals and decisions are unchanged and every branch head is unchanged.
2. **Given** the same reopened workspace, **When** each branch's undo/redo state is read, **Then** it equals the state
   before closing; **When** the person undoes once on the alternative, **Then** the alternative shows the content of
   its previous step and main's head and undo state are unchanged.
3. **Given** a planted switch that writes a version (MG-382 reverted), **When** the same series runs, **Then** the
   version count changes and the check fails.

---

### User Story 2 - Merge, restore, search, promotion and cleanup land on the right branch around switches (Priority: P1)

**Why this priority**: these are the history tools the full review found unproven around switches.

**Independent Test**: around switches on the reopened workspace, stage a merge, restore a version, search the history,
promote a candidate and preview a cleanup; check where each result lands and what was written.

**Acceptance Scenarios**:

1. **Given** main and the alternative changed the same note differently, **When** a merge from the alternative into
   main is staged, then the view switches away and back and it is staged again, **Then** both conflict tables are
   identical (same rows, keys and values) and staging wrote nothing.
2. **Given** the alternative is active, **When** an older version is restored, **Then** exactly one new version is
   appended to the alternative with exactly that version's content, and main's head is unchanged.
3. **Given** that restore, closed and reopened, **When** the history is searched for restores, **Then** the restore
   version is found on the alternative.
4. **Given** an assistant's candidate version on its own branch, **When** it is promoted as a named alternative,
   **Then** exactly one new branch whose head is that candidate (with its promote decision) is added and no existing
   branch head moves; **When** a promotion into main is only staged, **Then** nothing is written.
5. **Given** the reopened workspace, **When** a storage cleanup is previewed for an assistant candidate, **Then**
   nothing is written and the plan names no version that the person's branches (main, the alternative, the promoted
   alternative) contain.

### Edge Cases

- Switching to the branch already shown: nothing written.
- Switching to an unknown branch: refused, nothing written; archived branches stay covered by MG-382's check.
- A merge staged with conflicts is never applied by the switch.
- Undo on a branch with no previous step after reopening: refused, nothing written.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A view switch MUST write nothing to the workspace, before and after closing and reopening.
- **FR-002**: Each branch's undo/redo state MUST survive closing and reopening and any number of switches.
- **FR-003**: An undo after reopening MUST change only the active branch.
- **FR-004**: A staged merge's conflict table MUST be identical before and after a switch away and back, and staging
  MUST write nothing.
- **FR-005**: A restore MUST append exactly one version, with the restored content, to the active branch only.
- **FR-006**: History search after reopening MUST find the restore version on its branch.
- **FR-007**: Promotion as a named alternative MUST add exactly one branch (head = the candidate) and its decision,
  moving no existing head; a staged promotion MUST write nothing.
- **FR-008**: A cleanup preview MUST write nothing and its plan MUST name no version contained in a person's branch
  (asked about every eligible cleanup candidate; with none eligible, the refusal itself writes nothing).
- **FR-009**: Product code, schema, goldens and existing workspaces MUST stay unchanged.

### Key Entities

- **Record counts**: versions, branches, names, events, checkpoints, sessions, tasks, candidates, proposals, decisions.
- **Undo state**: the next undo and redo targets and the depths of one branch head.
- **Conflict table**: the ordered rows of a staged merge (key, title, base, current, incoming values, options).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 records written by at least 4 switches across one close and reopen (test `workspace.switch_journey`).
- **SC-002**: 100% of branches keep their undo/redo state across the reopen.
- **SC-003**: 0 differences between the two conflict tables; 0 records written by staging, searching or previewing.
- **SC-004**: exactly 1 version added by the restore and 0 head moves on the other branch.
- **SC-005**: the planted writing switch is caught (the check reports the changed count).

## Assumptions

- "Sessions" means closing the workspace file and opening it again in the same test (a new store and service).
- The view switch is the product's switch path (resolve the target and attach to it), not a GUI click; the GUI calls the
  same path (MG-382).
- The candidate version is saved by the assistant path that MG-388 promotes (author agent:<role> on a non-main branch).
