# Feature Specification: The critic's tools include the critique check and the MGL grammar, and every role is accounted for in a run (MG-2172)

**Feature Branch**: `feat/g-misc-small`
**Created**: 2026-12-19
**Status**: Draft
**Input**: MG-2172 AC-1..AC-2 (source CAP-0536; full review fix_ac, its AC-3 and AC-4 dropped as garbled duplicates):
the critique role's tool set offers the critique-support check and the MGL grammar tool within the per-role tool cap;
every shipped role profile is either dispatched in a coordinator run or listed by name as never run.

## Clarifications

### Session 2026-12-19

Answered with documented, reversible defaults (autonomous run, no owner question).

- Q: Where does the role dispatch section appear in a session's record? → A: As `role_dispatch` in the coordinator's
  session JSON, beside `usage`, with `dispatched` (role ids) and `never_run` (objects `{role, reason}`), both in the
  built-in role-profile order except `dispatched`, which is in run order.
- Q: When several reasons fit a role that never ran, which one is recorded? → A: The first that applies in this order:
  `dispatcher` (the coordinator profile), `not_runnable`, `not_in_session`, then the session's state at that role's turn
  (`step_budget`, `cancelled`, `awaiting_approval`, `failed`, `not_started`).
- Q: Is the reviewer dispatched when the session stops before the review step (cancelled or awaiting approval)? → A: No;
  it is dispatched only when the review step ran, otherwise never-run with the session's reason.
- Q: Which list of roles counts as "every shipped role profile"? → A: The 20 built-in role profiles of the role registry
  (the same 20 the role tool sets cover); custom roles a caller registers are not part of the check.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The critic can check its own statements and the MGL grammar (Priority: P1)

When the independent critic role consults Claude or a local Qwen model with tools, the model is offered two more
read-only tools: the critique-support check (MCP `evaluate.critique_support`, MG-747), which labels each statement of a
critique supported, contradicted, unsupported or not checkable against the song's measured facts, and the MGL grammar
tool (MCP `mgl.grammar`, MG-751), which returns the MGL grammar or the entry of one diagnostic code. The critic's set
stays within the per-role tool cap, so the tool list sent with every request stays short.

**Why this priority**: a critic that can check its claims against measured facts before it states them can avoid
unsupported statements; the grammar lets it name MGL problems by their registered codes.

**Independent Test**: `backlog.cap_0536.ac01_critique_subset_within_20_tools` reads the independent critic's tool set,
checks both tools are in it, counts the set against the cap, validates every role set against the in-app registry and
builds the critic's tools on a song workspace to call the critique check without naming a project.

**Acceptance Scenarios**:

1. **Given** the shipped role tool sets, **When** the independent critic's set is read, **Then** it names
   `evaluate.critique_support` (class read) and `mgl.grammar` (class analyze), has at most 16 entries (the table's cap,
   inside the owner's 20-tool limit) and no duplicate names.
2. **Given** the in-app registry, **When** every role set is validated, **Then** there are no issues: both tools exist,
   their declared classes match the registry, they are admissible and their offered schemas carry no project, session or
   path field.
3. **Given** the critic's tools built on a song workspace, **When** the model calls the critique check with only a
   critique text, **Then** the check runs on the bound song (facts measured from the song) and returns its statement map.
4. **Given** a planted set in which the critic has 17 tools, **When** the sets are checked, **Then** the check reports
   the cap problem for that role.

---

### User Story 2 - Every role of the product is accounted for in a run (Priority: P1)

A person or a researcher reading a coordinator run's record sees, for every one of the 20 shipped role profiles,
either that it was dispatched in the run or that it never ran and why. No role silently drops out of the record.

**Why this priority**: only part of the 20 role profiles can run in the coordinator's song flow; a record that names
only the roles that ran suggests the rest do not exist or were forgotten.

**Independent Test**: `backlog.cap_0536.ac02_every_role_dispatched_or_listed` runs offline coordinator sessions
(default roles; a short step budget; a cancelled session; a brief awaiting approval) and checks that the dispatched list
and the never-run list together hold every built-in role profile exactly once, each never-run entry with a known reason.

**Acceptance Scenarios**:

1. **Given** a completed default session, **When** its record is read, **Then** every role whose turn came is in the
   dispatched list in run order and every other built-in role is in the never-run list, each exactly once.
2. **Given** a session whose step budget stops it early, **When** its record is read, **Then** the roles not reached are
   never-run with reason `step_budget`.
3. **Given** a cancelled session, or a session waiting for approval of the lead plan, **When** its record is read,
   **Then** the roles whose turn had not come are never-run with reason `cancelled` or `awaiting_approval`.
4. **Given** a runnable role left out of the session's roles (for example `melody_specialist` in the default session),
   **When** any record is read, **Then** it is never-run with reason `not_in_session`; the coordinator profile itself is
   never-run with reason `dispatcher`; a built-in profile the coordinator has no stage for (none today besides the
   coordinator) would have reason `not_runnable`.
5. **Given** a planted record that leaves one role out of both lists, **When** the completeness check reads it, **Then**
   it fails naming that role.

### Edge Cases

- The reviewer is dispatched only when the review step ran; a session stopped before it lists the reviewer as never-run
  with the session's reason.
- A role started but proposing nothing is dispatched (its turn came).
- A session that failed before any role ran lists every role as never run with reason `failed` (or its earlier reason).
- An unknown role id in a record (not a shipped profile) is a completeness failure.
- The statistics-only content scope (MG-1227) does not withhold either new tool: neither returns notes.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The independent critic's role tool set MUST include `evaluate.critique_support` (read) and `mgl.grammar`
  (analyze), and MUST stay at or under the table's per-role cap of 16 tools (and so under the owner's 20-tool limit).
- **FR-002**: `evaluate.critique_support` MUST be offered only in the workspace binding, as a song-bound tool: the
  offered schema leaves out `project_id` (and every session, candidate or path field) and the handler fills in the bound
  song; it MUST never be offered in the session binding. When the bound song cannot be read the call fails with the
  song workspace's error code; a project id other than the bound song's is refused with `mcp.critique.unknown_project`.
- **FR-003**: `mgl.grammar` MUST be offered in both bindings and take only its optional `code` parameter.
- **FR-004**: The registry validation of all role tool sets MUST report no issues after the change, and the role-set
  rule check MUST still refuse a set over the cap.
- **FR-005**: A coordinator session's record MUST contain a role dispatch section with a dispatched list (roles whose
  turn came, in run order) and a never-run list (every other built-in role profile with a reason from: `dispatcher`
  (the coordinator profile itself, which runs the session and is never a role step), `not_runnable`, `not_in_session`,
  `step_budget`, `cancelled`, `awaiting_approval`, `failed`, `not_started` (the session has not been run yet)).
- **FR-006**: Together the two lists MUST name each of the 20 built-in role profiles exactly once, in every session
  status.
- **FR-006a**: A never-run role's reason MUST be the first that applies in the order `dispatcher`, `not_runnable`,
  `not_in_session`, then the session's state at its turn (`step_budget`, `cancelled`, `awaiting_approval`, `failed`,
  `not_started`).
- **FR-007**: A completeness check MUST exist that fails on a record leaving out a role, naming a role twice or naming
  an unknown role.
- **FR-008**: No benefit of the new critic tools is claimed; the run log or record makes no quality statement about them.

### Key Entities

- **Role tool set**: the per-role list of musical tools offered to a model (name, class, binding).
- **Role dispatch section**: per coordinator session, the dispatched roles and the never-run roles with their reasons.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The critic's tool set holds both tools and at most 16 entries; the planted 17-tool set is refused.
- **SC-002**: The role tool sets validate against the in-app registry with 0 issues.
- **SC-003**: In each of the tested sessions (default, step budget, cancelled, awaiting approval, not yet run), 20 of 20 built-in roles appear exactly once across the two lists.
- **SC-004**: The planted record missing one role fails the completeness check and names that role.

## Assumptions

- "The critique role" is the `independent_critic` profile; the analysts and reviewers are left as they are.
- "Support tool" is the MG-747 critique-support check and "grammar tool" the MG-751 `mgl.grammar` tool (source
  R-IDEA-2119).
- The table's cap of 16 stays; it is stricter than the owner's 20-tool rule, which the acceptance names.
- "Shipped role profile" means the 20 built-in role profiles of the role registry.
- The coordinator runs offline in the tests; no provider is called and no spend happens.
- Predecessors, all passed: MG-747 (critique-support check), MG-751 (`mgl.grammar`), MG-218 (coordinator), MG-611
  (role tool sets), MG-3601 (song-bound tools).
