# Feature Specification: MG-1713 MCP and role tools, operator: present

**Feature Branch**: `feat/r7-g133-roles` (spec folder `1713-mg-1713-mcp-and-role-tools-operator-present`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-1713 MCP and role tools, operator: present (source CAP-0258, nearest MG-331). AC-1 tool error message once; AC-3 midigenesis_ws_mcp option with no value prints that it needs a value and exits 2; AC-4 a proposal refused for lack of permission names --grant-propose. AC-2 dropped (covered by MG-645)."

**Dependency and data ownership**: Builds on MG-331 (song workspace host) and MG-196 (permission refusal). No open
predecessor. The host's argument handling is shared with the studio CLI group (slot 3).

## Clarifications

### Session 2026-12-22

Autonomous run (group agent rules): documented reversible defaults, not owner approvals.

- Q: Should the hint name only --grant-propose, or also keep the general wording? → A: The host replaces the
  "midigenesis_mcp --grant CAP" sentence with one naming `midigenesis_ws_mcp --grant-propose`; the capability
  (candidate.write) stays named in the first sentence (WSCLI-020 still holds).
- Q: Which refusals get the hint? → A: Refusals whose missing capability is candidate.write; project.mutate refusals keep
  their wording (the merge tools exist only with --grant-merge).
- Q: Does "a value that is another option" mean any value starting with "-"? → A: Values starting with "--" only;
  a folder named "-x" stays allowed.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A tool error reads once (Priority: P1)

An assistant calls a tool that fails. The error text it gets back states the failure once; today the same sentence is
printed a second time as a "(root)" detail line.

**Independent Test**: backlog.cap_0258.ac01_tool_error_message_once.

**Acceptance Scenarios**:

1. **Given** a tool call that fails with one message, **When** the response is read, **Then** that message occurs exactly
   once in the response text.
2. **Given** a call refused for invalid arguments with several issues, **When** the response is read, **Then** the
   leading line and each issue line still appear (each once).

### User Story 2 - A missing option value is named (Priority: P2)

An operator starts `midigenesis_ws_mcp --workspace` (no value), gives an empty value, or follows the option with another
option. The host prints `midigenesis_ws_mcp: --workspace needs a value` (or `--grant-merge needs a value`) and exits 2,
instead of a generic usage error or taking the next option as the value.

**Independent Test**: backlog.cap_0258.ac03_ws_mcp_option_needs_value.

**Acceptance Scenarios**:

1. **Given** `--workspace` as the last argument, **Then** stderr names `--workspace needs a value` and the exit code is 2.
2. **Given** `--workspace ""`, **Then** the same message and exit 2.
3. **Given** `--workspace --grant-propose`, **Then** the same message and exit 2 (the option is not taken as a folder).
4. **Given** `--grant-merge` as the last argument, **Then** stderr names `--grant-merge needs a value` and exit 2.

### User Story 3 - A refused proposal names its flag (Priority: P2)

On the song workspace host without the propose grant, a proposal call is refused; the refusal names `--grant-propose`,
the flag that would allow it, as well as the missing `candidate.write` capability.

**Independent Test**: backlog.cap_0258.ac04_refusal_names_grant_propose; its planted variant (a host without the hint)
fails the oracle.

**Acceptance Scenarios**:

1. **Given** the host without the grant, **When** `song.propose` is called, **Then** the refusal contains
   `--grant-propose` and `candidate.write`, and nothing is stored.
2. **Given** the general server `midigenesis_mcp`, **When** a call is refused, **Then** its refusal text is unchanged
   (it names `midigenesis_mcp --grant CAP`).

### Edge Cases

- An error with a field path keeps the path (once), without repeating the message.
- `--grant-merge` with a value keeps the MG-1710 checks (path-like and missing branch).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A tool error built from one message MUST put that message in the response text once; a field path, when
  given, follows on its own line without the message.
- **FR-002**: Argument-validation errors keep their leading line plus one line per issue.
- **FR-003**: `midigenesis_ws_mcp` MUST refuse `--workspace` and `--grant-merge` without a value (last argument, empty,
  or starting with `--`) with `midigenesis_ws_mcp: <option> needs a value` on stderr and exit code 2, nothing opened.
- **FR-004**: On the song workspace host, a permission refusal for candidate.write MUST name `--grant-propose`; the
  general server's refusal text is unchanged.
- **FR-005**: Offline; no tool added; catalogue and goldens unchanged unless they held a duplicated error (none do).

## Success Criteria *(mandatory)*

- **SC-001**: 0 repeated error messages across the checked failing calls.
- **SC-002**: 4 of 4 missing-value launches exit 2 naming the option.
- **SC-003**: 1 of 1 refused proposals name `--grant-propose`; the planted hintless host is caught (1 of 1).

## Assumptions

- The test of AC-3 runs the real host binary (built with Qt); in builds without it the test is not registered.
