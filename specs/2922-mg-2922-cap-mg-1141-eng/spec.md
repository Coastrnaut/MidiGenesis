# Feature Specification: MG-2922 Recovery view of an AI song run: skipped roles, one damaged part, roles never attempted

**Feature Branch**: `feat/r7-g007-privacy` (spec directory `2922-mg-2922-cap-mg-1141-eng`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2922 (new capability under MG-1141). AC-1: Show optional or skipped orchestration even when
required-window completeness passes. Allow recovering one damaged part and identifying which later roles were never
attempted. These are synthetic fixtures, not evidence. Oracle: pass when this holds; a planted run where it does not must be
rejected."

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is the recommended option, recorded as a reversible lead-agent default.

- Q: What is the test called, since the ledger row names none? → A: `backlog.mg2922.ac01`, after the feature id, beside the
  MG-2826 check `core.role_run_report`.
- Q: Where does the view appear? → A: As a new Qt-free record built from the session roles and the role outcomes, next to
  the MG-2826 work record; wiring it into a CLI or run record output is a later id (no output format changes now).
- Q: What counts as a damaged part? → A: A role outcome with the MG-1141 fallback flag set; its reason code is the recorded
  fallback reason code, or `fallback` when none was recorded.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A complete run still shows what was skipped (Priority: P1)

A person or researcher reads the record of an AI song run. Every requested role ran, so the run counts as complete. The record
must still show the runnable roles that were optional and did not run (for example the orchestration role), so "complete"
never hides that part of the work was skipped.

**Why this priority**: today a complete verdict reads as "everything ran"; the skipped optional roles are only visible in a
separate list that a reader can miss.

**Independent Test**: a synthetic run where every requested role has an outcome: the recovery view says complete, and lists
each optional role that did not run, with the count.

**Acceptance Scenarios**:

1. **Given** a run where all requested roles ran and the optional roles did not, **When** the recovery view is built,
   **Then** it says complete and lists every optional role that did not run, in run order.
2. **Given** a run where all requested and all optional roles ran, **When** the view is built, **Then** the skipped list is
   empty and the view still says so explicitly (an empty list, not a missing one).

### User Story 2 - One damaged part can be recovered, and the roles after it are named (Priority: P1)

A run stopped being fully model-written at one role: its part fell back (for example its answer was cut at the output limit),
and the run ended before some later requested roles were tried. The person must see which part is damaged, which later
requested roles were never attempted, and the exact list of roles to run again to recover that one part and finish the run.

**Why this priority**: without it, recovering means re-running the whole song, or guessing what was left out.

**Independent Test**: a synthetic run whose third requested role fell back and whose last two requested roles have no
outcome: the view names the damaged role and its reason code, names the two never-attempted roles, and the recovery list is
the damaged role followed by those two, in run order.

**Acceptance Scenarios**:

1. **Given** one damaged part and later requested roles without outcomes, **When** the view is built, **Then** damaged names
   that role and its reason code, never attempted names the later roles in run order, and recover lists the damaged role then
   the never-attempted roles.
2. **Given** one damaged part and every later role ran, **When** the view is built, **Then** never attempted is empty and
   recover lists only the damaged role.
3. **Given** no damaged part, **When** the view is built, **Then** damaged is absent (null) and recover lists only requested
   roles that never ran.

### Edge Cases

- More than one damaged part: the first in run order is the one to recover; the count of damaged parts is shown, so a reader
  knows more remain.
- A requested role with no outcome that comes before the damaged part is "not run", not "never attempted after the damage";
  it is in recover too, in run order.
- An outcome for a role that the run order does not know is ignored for ordering and listed under unknown roles.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The recovery view MUST say whether every requested role has an outcome (complete) and MUST always list the
  optional runnable roles that did not run, even when complete.
- **FR-002**: The view MUST name the first damaged part in run order (a role whose outcome fell back) with its reason code, and
  the number of damaged parts (roles with at least one fallback outcome).
- **FR-003**: The view MUST list the requested roles after the damaged part that have no outcome ("never attempted").
- **FR-004**: The view MUST give the recovery list: the damaged role (when there is one), then every requested role without an
  outcome, in run order, without duplicates.
- **FR-006**: Outcomes for roles outside the run order MUST be listed as unknown roles and never change the other fields.
- **FR-005**: CTest `backlog.mg2922.ac01` MUST use synthetic run fixtures,
  pass on the fixtures above, and reject a planted view that hides the skipped roles when complete or leaves a never-attempted
  role out of the recovery list.

### Key Entities

- **Run outcome**: one per role that ran: role, source, fallback flag and reason code (MG-1141 fields).
- **Recovery view**: complete, optional skipped, damaged (role, code) or none, damaged count, never attempted, recover,
  unknown roles.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100% of complete fixtures with skipped optional roles, the skipped roles are listed (count equal to the number
  of optional roles that did not run).
- **SC-002**: For the damaged-part fixture, the damaged role, its code and 2 of 2 never-attempted roles are named, and the
  recovery list has exactly 3 roles in run order.
- **SC-003**: Both planted views are rejected (2 of 2).
- **SC-004**: The view is built from the run record alone: 0 provider calls, 0 network connections.

## Assumptions

- Run order and the requested/optional split are the existing coordinator ones (MG-2826 work record): requested = the
  session's roles plus the review step; optional = runnable but not listed.
- "Required-window completeness" is read as "every requested role has an outcome"; windows of the GEN study are out of scope.
- The fixtures are synthetic run outcomes, not evidence of any real run.
