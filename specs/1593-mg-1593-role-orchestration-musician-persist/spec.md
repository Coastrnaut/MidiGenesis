# Feature Specification: Role tool turns and role tools off in the composer session (MG-1593)

**Feature Branch**: `feat/w1-g025-roles`

**Created**: 2026-12-18

**Status**: Draft

**Input**: Ledger row MG-1593 (CAP-0217, AC-1): "role tool turns and role tools off work on main." Test
`backlog.cap_0217.ac01_port_role_tool_option_main_product` (fail: option exists only on a side branch). Carried MG-1588
AC-1: runs with tools off are their own labelled arm, never pooled with tool-use arms or with MG-375's registered
comparison; the tools-off reference is "no tool definitions, one turn per role"; refused combinations are listed in the
test.

## Clarifications

### Session 2026-12-18

- Q: Can a resumed run change the tools setting and so mix arms? → A: No. A resume always reuses the recorded settings (tools on/off and turns), so one run never mixes arms; this is checked in the test instead of being a refusal.
- Q: Is the arm line written for offline runs? → A: Yes, so every run's log states its arm; offline runs send nothing either way.
- Q: Does the AI song flow get a turns control? → A: No; it keeps the default 4 with tools on (unchanged). The control is in the composer session panel.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Choose how many tool turns a role may take (Priority: P1)

In the composer session the musician sets "Tool turns per role" (2..8, default 4) next to "Let the AI use musical tools".
A run with a provider and tools on lets each role take at most that many provider turns. The run log names the arm:
"arm: tool use, up to N turns per role". The number is kept in the resume record so a resumed run keeps it.

**Acceptance Scenarios**:

1. **Given** tools on and 3 turns, **When** the run starts with a provider, **Then** the session's tool policy allows 3
   turns per role and the log says "arm: tool use, up to 3 turns per role".
2. **Given** a saved resume record with 3 turns, **When** it is reloaded, **Then** the turns are 3; an older record
   without the value loads the default 4.

### User Story 2 - Switch role tools off as a separate arm (Priority: P1)

With tools off, a provider run sends no tool definitions and each role makes one provider turn. The log says
"arm: tools off (no tool definitions, one turn per role)"; it is never labelled or counted as a tool-use run.

**Acceptance Scenarios**:

1. **Given** tools off and a (mock) provider, **When** the run finishes, **Then** every request sent had 0 tool
   definitions, each role made at most one provider call, and the log has the tools-off arm line.

### User Story 3 - Refused combinations (Priority: P1)

**Acceptance Scenarios**: each is refused before anything is sent, with a status that names the reason, and nothing starts:

1. tools on with turns outside 2..8 ("tool turns must be 2..8");
2. tools off with turns other than the default ("tools off makes one turn per role; turns do not apply").

A resumed run reuses the recorded tools setting and turns, so a run never mixes arms (Clarifications).

### Edge Cases

- Offline runs (no provider) make no provider turns; the arm line still states the setting chosen.
- The panel's turns box is disabled while tools are off, so the panel cannot form combination 2.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The session MUST accept a "tool turns per role" setting (2..8, default 4) used as the per-role turn limit
  when tools are on.
- **FR-002**: With tools off, provider requests MUST carry no tool definitions and each role makes at most one turn.
- **FR-003**: Each run MUST log exactly one arm line: "arm: tool use, up to N turns per role" or "arm: tools off (no tool
  definitions, one turn per role)".
- **FR-004**: The resume record MUST keep the turns; a missing value loads 4.
- **FR-005**: The two refused combinations MUST be refused before any request, naming the reason; nothing starts.
- **FR-006**: The panel MUST offer the turns box with the accessible name "Tool turns per role", disabled while tools are off.

### Key Entities

- **Tool arm**: tool use (with N turns) or tools off; recorded in the run log and the resume record.

## Success Criteria *(mandatory)*

- **SC-001**: In the test, 0 tool definitions are sent in the tools-off run and the arm lines match FR-003 (2 of 2 runs).
- **SC-002**: Both refused combinations are refused with 0 requests sent.
- **SC-003**: The chosen turns survive a resume-record round trip (1 of 1).

## Assumptions

- The provider in tests is the existing mock (protocol test, not a real model); no network.
- Pooling rules for experiments (never pooled with MG-375) are kept by the distinct arm label; experiment pipelines are
  out of scope.
