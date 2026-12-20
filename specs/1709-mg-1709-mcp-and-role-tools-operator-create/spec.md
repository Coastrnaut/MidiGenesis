# Feature Specification: One plan size limit for MCP and the command line (MG-1709)

**Feature Branch**: `feat/g-docs-mcp` (group branch; spec folder `specs/1709-mg-1709-mcp-and-role-tools-operator-create`)

**Created**: 2026-12-20

**Status**: Draft

**Input**: User description: "MG-1709 (MCP and role tools, operator: create; source CAP-0254 AC-2, P-E-0066 'apply same
plan size limit mcp'). AC-2: A large plan is accepted or refused the same way by MCP and CLI, with the same message. Test
backlog.cap_0254.ac02_plan_size_limit_parity [fail: One path accepts what the other refuses]."

**Ledger scope note**: CAP-0254 AC-1 (promote and merge commands) was removed by the full review as met by MG-654. This
feature carries AC-2 only.

**Background**: an operator who checks an MGL plan through the MCP tools (`mgl.validate`, `mgl.format`) and through the
command line (`midigenesis mgl validate`, `midigenesis mgl format`) gets different answers for a large plan today. The MCP
tools refuse a plan over 262144 characters through their input schema, with the schema checker's generic wording; the
command line reads plans up to 16 MiB and accepts them. A 300 KiB plan therefore passes on one path and fails on the
other, and the refusal names no limit the operator can act on.

## Clarifications

### Session 2026-12-20

Autonomous run: each answer is a reversible lead default under CLAUDE.md, reported in the agent's summary.

- Q: Over MCP, should an over-limit plan come back as a tool error result or as a protocol (JSON-RPC) error? → A: A tool
  error result with the code `mgl.plan_too_large` and the message, like the other MCP refusals of a tool's own rules;
  a protocol error stays reserved for malformed requests.
- Q: Does the limit also apply to `midigenesis mgl format --check` and `format --out`? → A: Yes. Every form of
  `mgl format` reads the plan first and is refused before any check or write.
- Q: What bound should the MCP input schema of `mgl.validate` and `mgl.format` advertise for `source`? → A: 1048576 (the
  MCP message limit), with the description stating the 262144-byte plan limit, so the tool itself, not the generic schema
  check, refuses an over-limit plan with the shared message (FR-005).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The same large plan gets the same answer on both paths (Priority: P1)

An operator (or an AI client over MCP) validates or formats a plan that is larger than the limit. Both paths refuse it
with the same code and the same message, which names the plan's size and the limit. A plan at the limit is accepted by
both paths (it is then validated or formatted as usual).

**Why this priority**: it is the whole acceptance: one path must never accept what the other refuses.

**Independent Test**: write a plan file of exactly 262144 bytes and one of 262145 bytes; run `midigenesis mgl validate`
and `midigenesis mgl format` on each, and send the same text to `mgl.validate` and `mgl.format` over MCP. The 262144-byte
plan is not refused for size on any of the four calls; the 262145-byte plan is refused on all four with the same message.

**Acceptance Scenarios**:

1. **Given** a plan of exactly 262144 bytes, **When** it is validated or formatted on the command line and over MCP,
   **Then** no path refuses it for size (each reports the plan's own diagnostics, if any).
2. **Given** a plan of 262145 bytes, **When** it is validated or formatted on the command line and over MCP, **Then** all
   four calls refuse it, and the message is the same text on every path: it states the plan's size in bytes and the
   limit of 262144 bytes (256 KiB).
3. **Given** a plan far over the limit (for example 2 MiB on the command line), **When** it is validated, **Then** it is
   refused with the same message, stating that plan's own size.

### Edge Cases

- A plan with multi-byte characters: the limit counts bytes of the UTF-8 text, not characters, on both paths, so a plan of
  100000 three-byte characters (300000 bytes) is refused on both.
- A plan whose size is over the MCP message limit (1 MiB per message): MCP refuses the message itself before any tool
  runs; this is a transport limit, not a plan check, and is out of scope (the command line refuses such a plan with the
  plan message).
- An empty plan keeps today's behaviour on each path (it is not a size question).
- The command line's other `mgl` subcommands (compile, inspect, patch, import, fuzz, decompile) keep their own input
  limits; only validate and format, the two commands with MCP twins, are aligned.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The plan size limit for validating and formatting an MGL plan MUST be 262144 bytes (256 KiB) of plan text,
  the same on the command line (`midigenesis mgl validate`, `midigenesis mgl format`) and over MCP (`mgl.validate`,
  `mgl.format`).
- **FR-002**: A plan at or under the limit MUST NOT be refused for its size on either path.
- **FR-003**: A plan over the limit MUST be refused on both paths with the refusal code `mgl.plan_too_large` and the same
  message: `the MGL plan is N bytes; the limit is 262144 bytes (256 KiB); shorten the plan or split it into sections`,
  where N is the plan's size in bytes.
- **FR-004**: The command line MUST print the message on its error output as `error: <message>` and exit with the
  validation exit code (5); nothing is written to standard output and no output file is written.
- **FR-005**: MCP MUST return the refusal as a tool error carrying the code and the same message, and MUST NOT fall back to
  the schema checker's generic wording for an over-limit plan that fits in one MCP message.
- **FR-006**: The limit and the message MUST come from one shared definition used by both paths, so they cannot drift.
- **FR-007**: The MCP tool descriptions of `mgl.validate` and `mgl.format` MUST state the limit in bytes; their input
  schema bound for `source` is the MCP message limit (1048576), so the size refusal comes from the tool (FR-005).
- **FR-009**: Every form of `midigenesis mgl format` (print, `--check`, `--out`) MUST apply the limit before any check or
  write.
- **FR-008**: The test `backlog.cap_0254.ac02_plan_size_limit_parity` MUST run the four calls at the limit and one byte
  over, and fail when one path accepts what the other refuses or when the two messages differ.

### Key Entities

- **Plan size limit**: 262144 bytes of plan text; one value shared by both paths.
- **Plan size refusal**: code `mgl.plan_too_large` plus the message of FR-003.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For plans of 262144 and 262145 bytes, all four calls agree: 0 size refusals at the limit, 4 of 4 refusals one
  byte over.
- **SC-002**: The over-limit message is byte-for-byte the same text on the command line and over MCP (1 distinct message).
- **SC-003**: A planted mismatch (one path's limit changed by one byte) makes the parity test fail.

## Assumptions

- 262144 bytes is kept as the limit because it is the value MCP clients already see in the tool schemas; the command
  line's 16 MiB read limit for validate and format was never a documented plan limit.
- The studio's own `studio mgl validate` (1 MiB file limit) is a third surface with its own catalog contract; it is out
  of scope here and noted for a follow-up.
- No network, provider or Qt is involved; the shared definition lives in the Qt-free core.
