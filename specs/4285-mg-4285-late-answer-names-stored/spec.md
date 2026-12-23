# Feature Specification: A late tool answer names what was stored (MG-4285)

**Feature Branch**: `fix/mg-4283-4285-true-messages`

**Created**: 2026-12-23

**Status**: Draft

**Input**: "An MCP tool finishing after its time limit answers mcp.tool.timeout although it already stored candidates (evolve.search can lose
its result). The answer must name what was stored, or nothing is stored. Choose the smallest honest way."

A tool call has 10 seconds. The server looks at the clock only when the tool has finished. If the time is over, it throws the tool's answer
away and sends `mcp.tool.timeout`, "retry with a smaller request". A tool that stores something has stored it by then. `evolve.search` stops
its search at the time limit on purpose, stores the best versions it has and answers with their ids. That answer always comes after the
limit, so it is always lost. The AI client tries again, and stored versions nobody knows of fill the session's 32 places.

## Clarifications

### Session 2026-12-23

No person was asked. Each answer is the careful and reversible default.

- Q: Name what was stored, or undo it? → A: name it: the tool's own answer already does (FR-001).
- Q: Does a late refusal of a storing tool stay as it is? → A: yes; it can say what was kept, for example after a part of a draft was stored
  (FR-001).
- Q: May a storing tool start when no time is left? → A: no; then nothing is stored and the answer says so (FR-002).
- Q: Does the answer get a new field "late"? → A: no; `evolve.search` already reports `stop_reason` "deadline" (FR-005).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A search that ran out of time still gives its result (Priority: P1)

An AI client starts a search that needs more than the time limit. It wants the best versions found so far.

**Why this priority**: the work is done and stored; only the answer is lost.

**Independent Test**: a real `evolve.search` call to the server with a short time limit and a large search; compare the ids in the answer with
`candidate.list`.

**Acceptance Scenarios**:

1. **Given** a search that reaches the time limit after it accepted a version, **When** the answer comes, **Then** it is a result, says that
   the search stopped at the deadline, and names every stored candidate.
2. **Given** a search that reaches the time limit before it accepted a version, **When** the answer comes, **Then** it is
   `mcp.tool.timeout` and says that nothing was stored.

---

### User Story 2 - No storing tool hides what it stored (Priority: P1)

The same holds for every tool that can store a candidate or change the song.

**Why this priority**: the check that loses the answer is one place for all tools.

**Independent Test**: a test tool that stores a candidate and finishes after the limit.

**Acceptance Scenarios**:

1. **Given** a storing tool that finishes late with a result, **When** the answer comes, **Then** the tool's own result is sent.
2. **Given** a storing tool that finishes late with a refusal, **When** the answer comes, **Then** the tool's own refusal is sent, because it
   says what was or was not kept.
3. **Given** a time limit that is over before a storing tool starts, **When** it is called, **Then** the tool does not run, and the answer is
   `mcp.tool.timeout` and says that nothing was stored.

---

### User Story 3 - Reading tools keep their time limit (Priority: P2)

A tool that only reads or exports loses nothing when its late answer is refused.

**Why this priority**: it keeps the rule that existing clients and tests know.

**Independent Test**: the existing check with a slow reading tool.

**Acceptance Scenarios**:

1. **Given** a tool that only reads or exports, **When** it finishes late, **Then** the answer is `mcp.tool.timeout`, as before.

### Edge Cases

- `melody.harmonize` checks the clock itself before it stores and says "nothing was stored": this answer now reaches the client unchanged.
- A storing tool that fails inside: the answer is `mcp.tool.internal_error`, as before.
- A result that is too large or does not fit its description is still refused after storing. That is another fault and is reported to the lead.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When a tool that can store a candidate or change the song finishes after its time limit, the server MUST send the tool's own
  answer, whether result or refusal.
- **FR-002**: When the time limit is over before such a tool starts, the server MUST NOT run it and MUST answer `mcp.tool.timeout` with the
  statement that nothing was stored.
- **FR-003**: Tools that only read or export MUST answer `mcp.tool.timeout` when they finish late, as before.
- **FR-004**: `evolve.search` MUST answer `mcp.tool.timeout`, with the statement that nothing was stored, when the time ended before it accepted
  a version. It MUST keep `mcp.evolve.no_candidate` for a search that ended for another reason.
- **FR-005**: No answer's fields, no tool description and no time limit changes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After a search that ran out of time, the ids in the answer and in `candidate.list` are the same set and not empty.
- **SC-002**: In every tested case with `mcp.tool.timeout`, `candidate.list` is as it was before the call.
- **SC-003**: With the fault put back, the check of SC-001 fails.

## Assumptions

- Whether a tool stores is taken from the tool's own declaration, which the permission check already uses.
- Undoing the stored work instead was rejected: the search result is good and was asked for.
- A late answer has already been waited for; sending it costs no more time than sending the refusal.
