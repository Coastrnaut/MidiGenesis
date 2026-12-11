# Feature Specification: CLI tool census (MG-1213)

**Feature Branch**: `feat/mg-1210-1214-cli-bridge` (spec folder `specs/1213-mg-1213-cli-tool-census`)

**Created**: 2026-12-11

**Status**: Draft

**Input**: User description: "MG-1213 cli-tool-census. Record the tools offered and used per CLI cell and check they equal
the API cell's tool set. Acceptance: census of a fake run equals the expected set; an extra or missing tool fails the
check. Gap analysis feature B4: a no-send census proving the CLI cell is offered the same tool names, descriptions and
projected schemas as the API request, recording the divergences (no strict)."

## Clarifications

### Session 2026-12-11

Autonomous run (CLAUDE.md "Work autonomously"): recommended defaults, recorded as reversible lead decisions.

- Q: Which side is the API tool set taken from: the tool definitions in memory, or the tools as the Claude request would
  serialize them? → A: The definitions the API loop sends (name, description, input schema), projected to the same
  three fields the bridge lists; `strict` is excluded from the digest and recorded as a divergence (FR-001, FR-005).
- Q: Does the order of tools matter? → A: No, sets are compared by name; the order is recorded but a different order is
  not a failure (the CLI may reorder) (FR-001).
- Q: How is the digest's canonical JSON defined? → A: The project's canonical JSON dump (object keys sorted, no spaces) of
  `{"description","inputSchema","name"}`, hashed with SHA-256 as lowercase hex (contracts/census.md) (FR-001).

## User Scenarios & Testing *(mandatory)*

Users: the research session, which must know that a CLI cell and an API cell offered the model the same tools before it
compares them, and the lead, who checks the census before any CLI lane starts.

### User Story 1 - Offered tools equal the API tool set (Priority: P1)

For one cell, the census compares the tools the API request would carry with the tools the bridge lists to the CLI:
names, descriptions and input schemas, tool by tool, through a digest per tool. Equal sets pass; an extra, missing or
changed tool fails and is named.

**Why this priority**: without it, a difference between arms could come from different tools, not from the backend.

**Independent Test**: census of each role's tool set through the bridge, then with a planted extra, a removed and an
altered tool.

**Acceptance Scenarios**:

1. **Given** a role's API tool set and the bridge listing of the same set, **When** the census runs, **Then** every
   digest is equal and the census passes.
2. **Given** the bridge listing has one extra tool, **When** the census runs, **Then** it fails and names the extra tool.
3. **Given** a tool is missing or its description or schema differs, **When** the census runs, **Then** it fails and
   names it under missing or changed.

---

### User Story 2 - The CLI offers nothing else (Priority: P1)

When the CLI reports the tools it offers the model at session start, every one must be a bridge tool under its CLI name
(`mcp__mgcell__<tool>`); any other tool (for example a built-in shell or file tool) fails the census.

**Why this priority**: the no-shell/file/network rule must be proven per cell, not assumed.

**Independent Test**: a recorded session-start tool list with only bridge tools passes; the same list with a built-in
tool fails.

**Acceptance Scenarios**:

1. **Given** a session-start tool list equal to the bridge tools' CLI names, **When** the census runs, **Then** it passes.
2. **Given** a session-start list with one built-in tool, **When** the census runs, **Then** it fails naming that tool.

---

### User Story 3 - Tools used are recorded (Priority: P2)

The census records which tools the model actually called (from the host's record), in order, and fails if any called
tool was not offered.

**Why this priority**: research reports tool use per arm; a call outside the offered set would be a breach.

**Independent Test**: a host record of calls gives the used list; a planted call outside the set fails.

**Acceptance Scenarios**:

1. **Given** a host record with calls to two offered tools, **When** the census runs, **Then** it lists both, in order,
   and passes.
2. **Given** a used tool outside the offered set, **When** the census runs, **Then** it fails naming it.

### Edge Cases

- An empty tool set on both sides: passes (plan-only cells have no bridge; the census records `tools: 0`).
- Duplicate names on one side: fails (`duplicate`).
- No session-start list available (older CLI or fake without it): recorded as `cli_offered: not_reported`, not a pass
  of that check and not a failure; research decides whether such cells count.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The census MUST compute, for each tool on each side, a digest (SHA-256 of the canonical JSON of name,
  description and input schema) and compare the two sides by name.
- **FR-002**: The census MUST fail when any tool is extra, missing, changed or duplicated, and MUST name each.
- **FR-003**: When a session-start tool list is given, the census MUST fail on any name that is not the CLI name of an
  offered bridge tool, and MUST record `not_reported` when none is given.
- **FR-004**: The census MUST record the tools called, in order, and fail on any called tool that was not offered.
- **FR-005**: The census MUST record the divergences of the CLI backend: input schemas are not enforced as strict by the
  CLI (the host still validates every input), and the per-turn call limit is a whole-loop cap (MG-1211).
- **FR-006**: The census MUST be produced without sending anything to any provider and without starting the real CLI;
  its record carries `backend: cli` and the `mock` flag of the run it describes.
- **FR-007**: The census record MUST be one JSON object with stable keys (contract `contracts/census.md`) so the cell
  record (MG-1215) can embed it.

### Key Entities

- **Census record**: backend, mock, pass, tools (count), expected and offered digests, extra, missing, changed,
  duplicate, cli_offered (list or `not_reported`), cli_unexpected, used, used_not_offered, divergences.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For every one of the 20 role tool sets, the census of the API set against the bridge listing passes with 0
  differences.
- **SC-002**: Each planted fault (extra, missing, changed, built-in tool offered, unoffered call) fails the census in 100%
  of cases and names the planted tool.
- **SC-003**: The census sends 0 provider requests and starts 0 CLI processes.

## Assumptions

- Owner ruling on the CLI defaults (relayed by the PM about 17:40 EST on 2026-12-11, verbatim "yea approved as
  recommended"): CLI cells form a separate arm, never pooled, with the CLI version recorded per cell (Q5; the census is
  part of that record); Claude Code credentials are never touched (Q6); transcripts stay in out/ run folders, only hashes
  committed (Q7; the census holds digests, no transcript text); isolation flags recorded on every cell (Q8; the
  session-start check above is the tool part of that proof).
- The GEN T arm's tool subset (`--tool-subset gen-t`, built in tests/tools/real_validation.cpp) is censused by the same
  function once MG-1215 wires the census into the run; this feature's tests cover the 20 role sets and synthetic sets.
- The session-start tool list comes from the CLI stream's `system/init` event, parsed by MG-1212.
