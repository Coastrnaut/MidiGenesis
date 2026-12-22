# Feature Specification: MG-1710 MCP and role tools, operator: guard

**Feature Branch**: `feat/r7-g133-roles` (spec folder `1710-mg-1710-mcp-and-role-tools-operator-guard`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-1710 MCP and role tools, operator: guard (source CAP-0255). AC-2: mgl.lint on an invalid plan returns ok false with findings (test backlog.cap_0255.ac02_mgl_lint_invalid_plan_not_ok). AC-3: --grant-merge naming a branch that does not exist, or a path-like name such as ../main, is refused at launch (test backlog.cap_0255.ac03_grant_refuses_missing_or_pathlike_branch). AC-1 dropped (covered by MG-654)."

**Dependency and data ownership**: Builds on MG-619 (`mgl.lint`), MG-1258 (engine-stage lint findings) and MG-654
(`midigenesis_ws_mcp --grant-merge BRANCH`, the person's launch decision naming the one branch merges may go into). No
open predecessor. `midigenesis_ws_mcp`'s argument handling is shared with the studio CLI group (slot 3); this feature
changes only the `--grant-merge` check.

## Clarifications

### Session 2026-12-22

Autonomous run (group agent rules): documented reversible defaults, not owner approvals.

- Q: Which exit code does a refused merge grant use? → A: 2, the usage code the server already uses for a bad `--grant-merge` name, for both the path-like and the missing-branch case.
- Q: Is the existence check done for `--grant-propose` too? → A: No; proposals go to a new draft branch, so only the merge target must exist.
- Q: Which messages are printed? → A: `midigenesis_ws_mcp: --grant-merge '<name>' is path-like (empty, . or .. segment, or a leading or trailing /)` and `midigenesis_ws_mcp: --grant-merge: no branch '<name>' in this workspace`, on stderr.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Lint never calls a broken plan fine (Priority: P1)

An operator (or a model through MCP) lints an MGL plan before compiling. When the plan is invalid, whether it cannot be
read at all or reads but breaks a lint rule, the answer says ok false and lists the findings, each with its rule,
severity and line.

**Why this priority**: AC-2; an ok true for a broken plan would send a broken plan to the compiler.

**Independent Test**: backlog.cap_0255.ac02_mgl_lint_invalid_plan_not_ok.

**Acceptance Scenarios**:

1. **Given** plan text that cannot be read (syntax error), **When** it is linted, **Then** ok is false, parseOk is false
   and at least one error finding is listed with its rule and line.
2. **Given** a plan that reads but breaks a lint or engine rule (for example two themes with one name), **When** it is linted,
   **Then** ok is false, errors is at least 1 and the findings name the rule.
3. **Given** a valid plan, **When** it is linted, **Then** ok is true and errors is 0 (control).

### User Story 2 - A merge grant names a real branch (Priority: P1)

An operator starts the workspace tool server and grants merges into one branch. If the branch does not exist in that
workspace, or the name looks like a path (for example `../main`, `/main`, `main/`, `a//b`, `./x`), the server refuses
at launch with a usage message naming the problem and exit code 2, before serving anything (the lock taken to
open the workspace is released on exit). A grant naming an existing branch starts as before.

**Why this priority**: AC-3; a grant must name exactly what the person meant, never a path or a branch that is not there.

**Independent Test**: backlog.cap_0255.ac03_grant_refuses_missing_or_pathlike_branch.

**Acceptance Scenarios**:

1. **Given** a workspace with only `main`, **When** the server is launched with `--grant-merge nope`, **Then** it exits 2,
   prints that the branch does not exist in the workspace and writes nothing on stdout.
2. **Given** the same workspace, **When** launched with `--grant-merge ../main` (and each other path-like form), **Then**
   it exits 2 with a message that the name is path-like.
3. **Given** the same workspace, **When** launched with `--grant-merge main` and its input closed at once, **Then** it
   starts and exits 0 (control).

### Edge Cases

- A name with a valid nested form such as `draft/take-2` stays allowed (no empty, `.` or `..` segment, no leading or
  trailing `/`).
- An archived branch counts as not available for merges and is refused like a missing one.
- The path-like check runs while reading arguments, before the workspace is opened; the existence check runs after it is
  opened and before the server serves.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `mgl.lint` MUST answer ok false, with at least one error finding naming its rule and line, for every plan
  that cannot be read or that breaks a lint or engine rule.
- **FR-002**: `midigenesis_ws_mcp` MUST refuse a `--grant-merge` name that has an empty, `.` or `..` segment, or starts or
  ends with `/`, with exit 2 and a message naming the name as path-like.
- **FR-003**: `midigenesis_ws_mcp` MUST refuse a `--grant-merge` name that is not an existing, non-archived branch of the
  opened workspace, with exit 2 and a message naming the branch, before serving and before granting anything.
- **FR-004**: A refused launch MUST write nothing on stdout.
- **FR-005**: A grant naming an existing branch MUST behave exactly as before.
- **FR-006**: The MCP tool catalogue, tool schemas and goldens are unchanged; offline only.

## Success Criteria *(mandatory)*

- **SC-001**: 2 of 2 invalid plans (unreadable, rule-breaking) lint ok false with findings; 1 of 1 valid plan lints ok.
- **SC-002**: 1 missing and 5 path-like names are refused at launch with exit 2 (6 of 6); 1 of 1 existing branch starts.

## Assumptions

- The test drives the real executable on a fresh local workspace (Qt builds only, like the other song-workspace server
  tests); the lint test calls the MCP registry in process.
- "Refused at launch" means before any reply is served.
