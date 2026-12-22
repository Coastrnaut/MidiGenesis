# Feature Specification: The privacy notice names who controls what the recipient keeps (extends MG-178)

**Feature Branch**: `feat/r7-g006-privacy` (spec folder `specs/2355-mg-2355-extends-mg-178-local-qwen-lm-studio-privacy-provider-consent`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2355 (extends passed MG-178 Local Qwen / LM Studio; rule-8 addition, source R8-082).
AC-1: show recipient retention role @ privacy-notice [test-addition]. Test backlog.r8_082.ac01 [fail: planted: MG-178
behaviour reverted to its passed state, so this ask fails]." Started under owner decisions 311 and 323 (group R7-G006).

## Clarifications

### Session 2026-12-22

Autonomous run (CLAUDE.md "work autonomously"): each answer is the recommended default, recorded as a reversible lead
decision.

- Q: Does the role statement also go into the payload preview and the provider studio, which show the same retention
  text? → A: No; only the privacy notice ("What is sent and to whom") gets it. The other places keep their text, so no
  other screen or record changes.
- Q: Is the role wording kept beside the retention text of each recipient, so the two cannot drift apart? → A: Yes; the
  role wording is part of the same per-recipient retention disclosure, and the notice copies it from there.

## Context

The in-app privacy notice ("What is sent and to whom", shown on the AI settings page) names the recipient of AI
requests and gives one retention sentence. It does not say who decides what the recipient keeps. The user guide's
"Where it is kept" table has that column ("Who controls it"): you, through the server's own settings, for a local
server such as LM Studio serving Qwen; that server's operator for an approved server on another computer; Anthropic and
your agreement with it for Claude. A musician using local Qwen through LM Studio reads only the in-app notice and
cannot tell from it that LM Studio's own settings, which they control, decide what is kept.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Local Qwen / LM Studio notice states recipient, retention and role (Priority: P1)

A musician selects the local server on this computer (LM Studio serving Qwen). The privacy notice states, in this
order of reading: who receives the requests (the local server at its address on this computer), what it keeps
(according to its own settings), and who controls that (you, through the local server's own settings; MidiGenesis does
not operate it).

**Why this priority**: it is the residual of AC-1 for the parent feature's provider.

**Independent Test**: build the notice for the local server provider and check the three statements are present, each
once, recipient first, the role statement directly after the retention statement, with the fixed role wording.

**Acceptance Scenarios**:

1. **Given** the local server provider at 127.0.0.1:1234, **When** the notice is built, **Then** it holds the recipient
   statement, the retention statement and a role statement naming "you, through the local server's own settings".
2. **Given** the notice of the passed MG-178 state (no role statement), **When** the same check runs, **Then** it fails
   (planted fault).

---

### User Story 2 - The same rule for every recipient (Priority: P2)

The role statement is present for every provider, with the wording of the guide's table: an approved server on another
computer ("that server's operator"), Claude ("Anthropic, under your own agreement with it") and offline ("nobody: nothing
is sent").

**Independent Test**: build the notice for each of the four recipients and check the role statement's wording.

**Acceptance Scenarios**:

1. **Given** each of local server, approved remote server, Claude and offline, **When** the notice is built, **Then**
   its role statement carries that recipient's fixed wording and is marked as not sent.

### Edge Cases

- The test provider (mock): role "nobody: test provider, nothing leaves this computer".
- Every existing statement keeps its text and relative order; the role statement is the only addition.
- A missing destination (no address configured): the recipient statement already handles it; the role statement does
  not depend on the address.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The privacy notice MUST carry exactly one role statement (stable id `retention_control`) directly after the
  retention statement, for every provider.
- **FR-002**: The role wording MUST be fixed per recipient: local server on this computer: "Who controls what it keeps:
  you, through the local server's own settings; MidiGenesis does not operate it."; approved server on another computer:
  "Who controls what it keeps: that server's operator, not MidiGenesis."; Claude: "Who controls what it keeps: Anthropic,
  under your own agreement with it; MidiGenesis is not a party to it."; offline and test provider: "Who controls what it
  keeps: nobody; nothing leaves this computer."
- **FR-002a**: The role wording MUST come from the same per-recipient retention disclosure as the retention text; only
  the privacy notice shows it (the payload preview and the provider studio are unchanged).
- **FR-003**: The role statement MUST be marked as not sent (it describes the recipient, not request content).
- **FR-004**: Every existing statement MUST keep its text, its id and its relative order.
- **FR-005**: Building the notice MUST make no network connection and read no file.
- **FR-006**: CTest `backlog.r8_082.ac01` MUST check FR-001..FR-003 for the four recipients and MUST fail on a planted
  notice without the role statement.

### Key Entities

- **Privacy notice**: the ordered list of statements shown as "What is sent and to whom".
- **Role statement**: who controls what the recipient keeps; fixed text per recipient kind.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 4 of 4 recipient kinds (plus the test provider) carry the role statement with their fixed wording.
- **SC-002**: The planted notice without a role statement is caught (1 of 1).
- **SC-003**: Zero changes to existing statements; zero outbound connections.

## Assumptions

- "Role" means the recipient's role over retained data (who controls what it keeps), the "Who controls it" column of the
  user guide; it is not a MidiGenesis studio role.
- "Privacy notice" is the in-app "What is sent and to whom" summary; the user guide's longer notice already has the
  column and is not changed.
