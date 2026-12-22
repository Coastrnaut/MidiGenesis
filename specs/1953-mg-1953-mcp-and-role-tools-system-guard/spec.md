# Feature Specification: MG-1953 MCP and role tools, system: guard

**Feature Branch**: `feat/r7-g133-roles` (spec folder `1953-mg-1953-mcp-and-role-tools-system-guard`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-1953 MCP and role tools, system: guard (source CAP-0404). AC-1: keep the product default of 8 calls per turn; add a recorded per-run option (calls per turn) that a study arm sets to 1; with the option at 1 a two-call turn is refused with its code. AC-2: test mcp.exit_on_closed_stdout: midigenesis_mcp exits cleanly with code 0 when the client closes its stdout. AC-4: test ai.plan_loop_stops_on_valid: the plan tool loop ends as soon as the checker reports the plan valid, and each checker message names the line and the rule. AC-3 dropped (research-only)."

**Dependency and data ownership**: Nearest MG-191 (MCP server) and MG-198 (host configuration); builds on MG-174
(strict client tool loop, which already refuses more than 8 calls in one assistant turn with `tool.too_many_calls`) and
MG-611 (role tool loops and their provenance). No predecessor is open. The Study-400 preregistration that sets and
records the option for its arm is research's, not part of this feature.

## Clarifications

### Session 2026-12-22

Autonomous run (group agent rules): documented reversible defaults, not owner approvals.

- Q: Which check decides that a plan is valid? → A: The same checks as `midigenesis mgl validate` (and the `mgl.validate` MCP tool): valid exactly when that validation reports ok.
- Q: Where does a run set calls per turn? → A: On the run's role tool policy, the one setting every role tool loop of that run reads; the run log line that offers a tool loop also names the setting when it is not 8.
- Q: How is a plan-check message worded? → A: `line <n>: <rule>: <message>`, one per diagnostic, in validation order; line 0 when the diagnostic has no line.
- Q: What does the plan loop return when it stops? → A: The plan text of the call whose check reported valid, ok true; the provider is not asked for a closing text.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A study arm turns parallel tool use off (Priority: P1)

A study runner configures a run whose roles use tools. In one arm the runner sets the calls-per-turn option to 1, so a
model that asks for two tools in one turn is refused rather than served; the run record shows the setting. Every other
run keeps the product default of 8 calls per turn and its records stay as before.

**Why this priority**: AC-1; without the option a study cannot isolate the effect of parallel tool calls.

**Independent Test**: backlog.cap_0404.ac01_calls_per_turn_option passes; its planted variant (the option not passed to
the loop) fails.

**Acceptance Scenarios**:

1. **Given** a role tool run with the option at 1, **When** the model asks for two tool calls in one turn, **Then** the
   turn is refused with `tool.too_many_calls`, no tool of that turn runs, and the role's record names calls per turn 1.
2. **Given** a run with the option at 1, **When** the model asks for one call per turn, **Then** the loop runs as usual.
3. **Given** a run that does not set the option, **When** the model asks for two calls in one turn, **Then** both run
   (default 8) and the role's record has no calls-per-turn entry, exactly as before this feature.
4. **Given** an option value outside 1..8, **When** the run is configured, **Then** it is held to the nearest bound.

### User Story 2 - The MCP server ends cleanly when its client goes away (Priority: P1)

An MCP host starts `midigenesis_mcp`, sends a request and closes the pipe it reads replies from while keeping the
request pipe open. The server must notice that it can no longer reply and exit with code 0 within a few seconds,
neither hanging nor crashing.

**Why this priority**: AC-2; a server that hangs or dies on a broken pipe leaves orphan processes behind hosts.

**Independent Test**: mcp.exit_on_closed_stdout.

**Acceptance Scenarios**:

1. **Given** a running server whose output pipe was closed by the client, **When** the client sends one request and
   keeps its input open, **Then** the server exits with code 0 within 15 seconds.
2. **Given** the same check run against a planted stand-in that keeps running after its output is closed, **Then** the
   check reports the hang and fails.

### User Story 3 - The plan loop stops at the first valid plan (Priority: P1)

A model writes an MGL plan with a plan-check tool. Each check message names the line and the rule that failed, so the
model can fix it. As soon as a check reports the plan valid, the loop ends with that plan and sends no further request.

**Why this priority**: AC-4; continuing after a valid plan spends provider turns for nothing.

**Independent Test**: ai.plan_loop_stops_on_valid; its planted variant (the loop does not stop on a valid check) fails.

**Acceptance Scenarios**:

1. **Given** a scripted model that first checks an invalid plan and then a valid one, with a third answer ready,
   **When** the plan loop runs, **Then** exactly two requests are sent, the loop ends ok and returns the valid plan.
2. **Given** the invalid plan's check result, **When** it is read, **Then** every message carries a line number and a
   rule id.
3. **Given** the planted variant that keeps going after a valid check, **When** the same script runs, **Then** a third
   request is sent and the check fails.

### Edge Cases

- A turn that holds a valid check and another call: the loop still stops after that turn's results; nothing more is sent.
- A plan that never becomes valid: the loop ends at its normal turn bound, ok false, with the last check messages.
- A message without a known line (for example a parse error at end of input) names line 0 and the rule.
- On platforms where writing to a closed pipe raises a signal, the server must not die from it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The product default MUST stay 8 calls per turn for every role tool loop.
- **FR-002**: A run MUST be able to set calls per turn (1..8, out-of-range values held to the bound) for its role tool
  loops; the setting MUST reach every role tool loop of the run.
- **FR-003**: With calls per turn at N, an assistant turn with more than N tool calls MUST be refused with
  `tool.too_many_calls` before any tool of that turn runs.
- **FR-004**: A role record of a tool loop run with a non-default setting MUST record `calls_per_turn`; records of runs at
  the default MUST be unchanged byte for byte.
- **FR-005**: `midigenesis_mcp` MUST exit with code 0, within 15 seconds, when a reply cannot be written because the
  client closed the output pipe, also while its input stays open; it MUST NOT be killed by a broken-pipe signal.
- **FR-006**: The plan loop MUST offer exactly one read-only plan-check tool (no shell, file, network or code tool; it reads no files and changes nothing) that runs the same checks as MGL validation (`midigenesis mgl validate`); a plan is valid exactly when that validation reports ok.
- **FR-007**: Every plan-check message MUST name its line number and its rule id, worded `line <n>: <rule>: <message>` (line 0 when unknown).
- **FR-008**: The plan loop MUST end, without another provider request, after the turn in which a plan check reported
  the plan valid, returning that plan.
- **FR-009**: Offline only: tests use scripted providers and local processes; no provider is called and nothing is spent.
  The MCP tool catalogue is unchanged.

### Key Entities

- **Calls-per-turn option**: a per-run integer 1..8 (default 8) on the role tool policy, recorded in role records when
  not 8.
- **Plan check result**: valid flag plus messages, each with line, rule and text.

## Success Criteria *(mandatory)*

- **SC-001**: With the option at 1, 1 of 1 two-call turns is refused with `tool.too_many_calls` and 0 tools run.
- **SC-002**: The server exits 0 within 15 s after its output pipe is closed in 1 of 1 runs; the planted hang is caught.
- **SC-003**: The plan loop sends exactly 2 requests for the invalid-then-valid script (not 3); 100% of check messages
  name a line and a rule; the planted no-stop variant is caught.
- **SC-004**: 0 changes to the MCP tool catalogue and to default-run records.

## Assumptions

- "Recorded" means the role's provenance record of the run (the record a study reads); the study prereg wording is
  research's.
- The plan-check tool is a client tool of the plan loop (not an MCP registry tool), so the MCP catalogue is unchanged.
- The planted stand-in for AC-2 is the existing MG-968 MCP stand-in with a new hang-on-closed-output mode, used only by
  the test.
