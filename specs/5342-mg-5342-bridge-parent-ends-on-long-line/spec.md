# Feature Specification: The bridge's parent ends the bridge after refusing an over-long line

**Feature Branch**: `feat/g18-small-faults-2` (ledger id MG-5342, spec folder `specs/5342-mg-5342-bridge-parent-ends-on-long-line`)

**Created**: 2026-12-29

**Status**: Draft

**Input**: MG-5342; audit of MG-1210 (`audit-700/other-faults.md`, `closeout/reads-audit-other.md` section 4).

## Background (facts at 21355ace47)

In an experiment with Claude Code the musical tools run in the parent program. The bridge is a small process between the two; it hands each
tool call to the parent as one line of text. FR-007 of MG-1210 says that a line over 1 MiB, on either side, is refused **and ends the
bridge**. The bridge does so. The parent only refuses:

1. After the refusal the parent keeps serving, so the experiment goes on after a broken message.
2. When the long line arrives in pieces, the first piece over the bound is refused, the rest is read as a new line and gets a second answer.
   The next call then reads that second answer as its own.

No tool runs on such a line and nothing is sent. The parent's side is part of the test programs, not of the studio.

## Clarifications

### Session 2026-12-29

Autonomous run: each question is answered with a documented default (reversible).

- Q: Must the refusal still reach the bridge before the end? → A: Yes when the bridge reads it within one second. The parent keeps the
  connection open for at most that second, answers nothing more and then closes it. A bridge that closes earlier ends it earlier.
- Q: What happens to lines that arrived before the long one? → A: They are answered as today. Whatever comes after the refusal is dropped.
- Q: Must the experiment's record name the end? → A: Not here. The model sees a failed tool server, as with any lost bridge.
- Q: Does the bound change? → A: No. 1 MiB (1,048,576 bytes) without the line end is still accepted.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A broken message ends the bridge (Priority: P1)

**Why this priority**: it is the rule of MG-1210; after it the parent can't answer the wrong call.

**Independent Test**: connect to the parent and send a line over the bound, whole and in pieces; read until the connection ends.

**Acceptance Scenarios**:

1. **Given** a connected bridge, **When** a line over 1 MiB arrives at once, with a good call after it, **Then** the parent gives one answer, the
   refusal `bridge.protocol`, runs no tool and ends the connection.
2. **Given** a connected bridge, **When** the same line arrives in pieces, **Then** there is one answer as well, and the end.
3. **Given** a line of exactly 1 MiB, **When** it arrives, **Then** it is answered as before and the bridge goes on.

### Edge Cases

- The bridge closes at once after reading the refusal: the parent notices the end, as before.
- A second connection is still refused and never takes the place of the ended one.
- A long line isn't held back for the turn limit (MG-4433), as before.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The parent MUST answer a line over 1 MiB with exactly one refusal, `bridge.protocol`, however the line arrives.
- **FR-002**: After that refusal the parent MUST answer nothing more, MUST run no tool, and MUST end the connection within 1.5 seconds of
  serving.
- **FR-003**: Lines up to 1 MiB, lines before the long one, malformed short lines and extra connections MUST be treated as before.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 1 answer to a long line in 2 of 2 ways to send it (before: 2 answers when it comes in pieces).
- **SC-002**: The connection is ended in 2 of 2 cases (before: 0 of 2), with 0 tools run.

## Assumptions

- Nothing here sends anything to a provider, stores anything or asks the person anything; there is no privacy effect and no new wording.
- The refusal keeps its code and its words "line too long".
