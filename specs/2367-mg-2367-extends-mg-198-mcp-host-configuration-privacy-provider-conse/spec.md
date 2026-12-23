# Feature Specification: MG-2367 MCP connection readiness steps (extends MG-198)

**Feature Branch**: `feat/r7-g007-privacy` (spec directory `2367-mg-2367-extends-mg-198-mcp-host-configuration-privacy-provider-conse`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2367 (extends the passed MG-198 MCP host configuration). Rule-8 addition. AC-1: show an MCP
connection readiness step in the connection diagnostics (test backlog.r8_094.ac01, which fails when MG-198 behaviour is reverted).
AC-2: installing a copy outside the build tree is a documented user step; no test runs it."

## Clarifications

### Session 2026-12-22

Autonomous run: documented reversible defaults (lead decision under owner decisions 311 and 323), no owner question.

- Q: Where does the readiness section go, stdout or stderr? → A: stdout, after the tool-name list, as `//` comment lines like
  the rest of the MG-198 text, so pasted JSON blocks between the begin and end markers are untouched.
- Q: What is the exact line form of a step? → A: a heading line `// Connection readiness (4 steps; this generator cannot see
  the host, so the handshake is never marked ready):` then one line per step `// N. <step name> [<state>]: <action>`; states are
  written exactly `ready`, `action needed`, `to do by you`, `not observed`.
- Q: Does the host choice change which steps are printed? → A: no, always 4 steps; only the action text of steps 2 and 3 follows
  the host (`claude-code`, `mcp-json`, `claude-desktop`, or both families for `all`).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See what is left before the host can connect (Priority: P1)

A person registering the MidiGenesis MCP server with Claude Code or Claude Desktop asks the server to print its host
configuration. Besides the registration text (MG-198), the output now ends with a "connection readiness" section: the ordered
steps to a working connection (1 install a copy outside the build tree, 2 register with the host, 3 restart or reload the host,
4 confirm the handshake), each with a state. The person sees at a glance which step still needs action, for example that the
executable they asked to register lies in a build tree.

**Why this priority**: it is the whole ask of AC-1; MG-198 only printed a stderr warning that is easy to miss.

**Independent Test**: render the configuration for an installed path and for a build-tree path; the readiness section is present
in both, lists the four steps in order, and the install step reads "ready" for the installed path and "action needed" for the
build-tree path.

**Acceptance Scenarios**:

1. **Given** an executable path outside any build tree, **When** the person prints the configuration, **Then** the readiness section
   lists four numbered steps in order and step 1 is "ready".
2. **Given** an executable path inside a build tree (a component `build`, `out`, `build-*` or `cmake-build*`), **When** the
   configuration is printed, **Then** step 1 is "action needed" and names the documented install step.
3. **Given** any request, **When** the configuration is printed, **Then** steps 2 and 3 are "to do by you" with the host action
   for the requested host(s), and step 4 is "not observed" and never "ready", because the generator cannot see a handshake.
4. **Given** a refused request (bad path, name or grant), **When** it is printed, **Then** nothing is printed on stdout, as before.

---

### User Story 2 - Install step documented (Priority: P2)

The person reading the MCP guide finds the install-a-copy step as a numbered user step, and the readiness section points to it.

**Why this priority**: AC-2; the guide already has the step (MG-198), it needs to be linked from the readiness output and named as
a user step that no test runs.

**Independent Test**: the guide has the "Install a copy outside the build tree" step and a short description of the readiness
section; reading it is enough (no test installs anything).

**Acceptance Scenarios**:

1. **Given** the MCP guide, **When** the person reads the host configuration part, **Then** it describes the readiness section and
   states that installing the copy is a user step that no test runs.

### Edge Cases

- No `--root` given: readiness still printed; the existing "no --root" warning stays on stderr.
- Host `all`: steps 2 and 3 name the actions for both Claude Code and Claude Desktop.
- The stderr build-tree warning of MG-198 is kept unchanged; the readiness section adds to it, it does not replace it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The printed host configuration MUST end with a section headed `connection readiness` listing exactly four
  numbered steps in this order: install, register, restart, handshake, in the line form given in Clarifications.
- **FR-002**: Each step MUST carry one state from the fixed set `ready`, `action needed`, `to do by you`, `not observed`.
- **FR-003**: The install step MUST be `action needed` when the executable lies in a build tree (the MG-198 build-tree rule) and
  `ready` otherwise, and MUST point to the install step of the MCP guide.
- **FR-004**: The register and restart steps MUST be `to do by you` and name the action of each requested host (Claude Code:
  run the printed command or paste `.mcp.json`; Claude Desktop: merge the entry and fully restart Desktop).
- **FR-005**: The handshake step MUST always be `not observed` and say how the person confirms it (`claude mcp list` shows the
  server connected; Desktop shows the server's tools), never claiming a handshake.
- **FR-006**: The readiness section MUST be pure text from the request: no file read or written, no process started, no network
  connection, no host configuration file edited.
- **FR-007**: Refused requests MUST keep MG-198 behaviour (exit 2, nothing on stdout); all MG-198 text above the new section
  MUST stay byte-identical.
- **FR-008**: The MCP guide MUST describe the readiness section and state that installing a copy outside the build tree is a user
  step that no test runs (AC-2).
- **FR-009**: CTest `backlog.r8_094.ac01` MUST check FR-001..FR-005 and FR-007 and MUST fail against the MG-198 behaviour (no
  readiness section) and against a planted fault where the install step ignores the build-tree path.

### Key Entities

- **Readiness step**: number (1..4), name, state, one-line action text.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For 100% of accepted requests the output contains the readiness section with 4 steps in order.
- **SC-002**: The install step state matches the build-tree rule for every path in the test set (at least 3 build-tree and 2
  installed paths).
- **SC-003**: The handshake step is never `ready` in any output (0 of all test outputs).
- **SC-004**: The MG-198 tests (unit and print-config) still pass unchanged.

## Assumptions

- "Connection diagnostics" is the `--print-config` output of MG-198, the only connection-setup diagnostic the MCP server has.
- Readiness is advisory text; it does not change the exit code (0 for accepted requests).
- No real host is run by any test (zero outbound connections; observed handshakes stay the MG-201 owner record).
- The section is appended after the tool-name list so all earlier text is unchanged.
