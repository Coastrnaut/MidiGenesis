# Feature Specification: Round 4 scripted journeys

**Feature Branch**: `606-mg-606-round-4-scripted-journeys` (spec directory; work happens on the agent worktree branch)

**Created**: 2026-12-02

**Status**: Draft

**Input**: Plan entry MG-606 (dependency MG-605) in docs/round4/round4-plan.md and autocreator.md: "Scripted journeys for
start screen, Claude connect (mock), local detect, AI song creation, fallback, Panels tab switching and review.
Acceptance: Interactions and error rates measured; labelled scripted, not human usability." Lead brief 2026-12-02 adds
the MG-611 path: an AI song run with a tool-capable mock provider goes through the role tool loop (tools on by default,
the composer checkbox, proposals staged for approval), and asks to reuse the existing usability/journey harnesses
rather than a parallel framework.

## Context

Round 4 (MG-582..MG-605, MG-611) made the studio AI-first: a start screen on launch, a paste-key Claude connection, an
auto-detected local model, an announced offline fallback, the five-step AI song flow, Studio and Panels top-level tabs
and one Review page. Round 3 measured its journeys with the MG-552 task success harness (synthetic input to the real
studio window, interaction counts, step error rate, completion rate, oracles over the stored song). No Round 4 surface
has been measured that way yet. This feature adds the Round 4 journeys to that harness and records them.

## Clarifications

### Session 2026-12-02

Resolved autonomously with reversible documented defaults (owner rule: work autonomously; no questions held).

- Q: Should the Round 4 journeys go into the MG-552 task success harness or into the MG-314 usability baseline tool?
  → A: The MG-552 harness (journeys with oracles, error rates and a checked record); the MG-314 baseline stays the
  Round 3 J1..J6 reference and is not re-recorded because none of its journeys changed.
- Q: Which provider does the AI song journey use, and which the tool-loop journey? → A: AI song: the MOCK loopback
  local model reporting no tool use (plan through the real OpenAI-compatible adapter to the mock server); tool loop: a
  scripted MOCK Claude adapter at the factory seam that reports tool use, so the two journeys measure different paths.
- Q: How is the start screen opened in the timed part? → A: As on launch (the shell's launch rule, a counted launch step
  with no input) for start-screen journeys; Compose with AI from it for the connection journeys.
- Q: Does a dialog that comes back to the front after the dialog over it closed count as a new dialog? → A: No; the
  harness treats a modal it has already handled in this run as known (not counted, not an error).
- Q: What does "error rate" mean in the record? → A: The existing step error rate (error steps / attempted steps) and
  completion rate per journey, recomputed by the checker; expected-refusal steps are counted separately.

## User Scenarios & Testing *(mandatory)*

Actors: the owner and the lead reading a scripted measurement; the scripted "person" is synthetic input only.

### User Story 1 - Start screen journeys are measured (Priority: P1)

The studio opens without a song; the start screen appears as it does on launch; the scripted person composes offline
from it and reaches the composing state, or follows Compose with AI.

**Why this priority**: The start screen is the Round 4 entry point (target: composing state in at most 3 actions).

**Independent Test**: Run the start-screen journey; the report shows its interaction counts, step error rate, the
composing state reached and nothing contacted.

**Acceptance Scenarios**:

1. **Given** a first launch without a song, **When** the start screen shows and Compose offline is pressed, **Then**
   the composing state is reached, the offline choice is announced, and the number of primary actions is recorded.
2. **Given** the offer is pending, **When** the journey ends, **Then** no loopback probe, model list request or
   provider chain happened (counted, zero).

### User Story 2 - Connection journeys are measured (Priority: P1)

Compose with AI leads to Connect Claude (scripted MOCK model list, fake key), to a detected MOCK loopback local model
("Use local model"), or, when the MOCK model list fails, to an announced offline fallback with "Continue offline".

**Why this priority**: Online-first connection is the core Round 4 change and must never be silent.

**Independent Test**: Run each connection journey; the report shows counts and oracles: connected target, key stored
only in the test credential store, consent recorded, exactly one fallback announcement, never resent.

**Acceptance Scenarios**:

1. **Given** no local model, **When** the fake key is pasted and Connect pressed, **Then** the newest MOCK Opus is
   connected, the key is only in the test credential store and consent is recorded.
2. **Given** a MOCK loopback server reporting a loaded model, **When** "Use local model" is pressed, **Then** the local
   target is connected with derived parameters and only that loopback port was contacted.
3. **Given** the MOCK model list fails, **When** Connect is pressed, **Then** one fallback announcement is shown, focus
   goes to Compose offline, Continue offline reaches offline mode and the model list was asked exactly once.

### User Story 3 - AI song creation and the MG-611 tool loop are measured (Priority: P1)

With a connection, the scripted person writes a brief, asks for a plan, approves it, the roles generate, and the person
approves one staged change. With a tool-capable MOCK provider the roles go through the tool loop: the composer's tools
switch is on by default, tool calls are answered by the studio, proposals are staged and nothing changes the song
until the person approves.

**Why this priority**: The AI song flow is what the start screen leads to; MG-611 changed how roles use the provider.

**Independent Test**: Run the AI song and tool-loop journeys; the report shows counts and oracles over the stored song
(main unchanged before approval, changed by exactly the approved step).

**Acceptance Scenarios**:

1. **Given** a connected MOCK provider, **When** the plan is asked for and approved, **Then** the flow reaches the
   approval step with at least one staged change and the main branch head is unchanged.
2. **Given** staged changes, **When** the person approves one, **Then** the main branch gets a new committed version.
3. **Given** a tool-capable MOCK provider and the tools switch on (default), **When** the roles generate, **Then** at
   least one request offered tools, at least one tool call was answered in a follow-up request, and the run log says a
   tool loop was offered and labels the mock as a protocol test.

### User Story 4 - Workspace navigation journeys are measured (Priority: P2)

The scripted person switches between the Studio and Panels tabs with Ctrl+Tab, opens a panel from the Panels tab, and
reaches the Review page and its sections with the keyboard.

**Why this priority**: Navigation was reorganized in Round 4 (MG-596..MG-600).

**Independent Test**: Run the navigation journeys; counts per switch and oracles (song, revision and transport
unchanged by switching; Review sections reached).

**Acceptance Scenarios**:

1. **Given** the Studio tab, **When** Ctrl+Tab is pressed twice, **Then** Panels then Studio are shown, the song and
   revision unchanged.
2. **Given** the Studio tab, **When** Ctrl+4 and Ctrl+5 are pressed, **Then** the Review page shows its default
   section and then History.

### Edge Cases

- A step whose control is not reachable is recorded as a gap with its owning feature, never faked.
- A dialog that returns to the front after a dialog above it closed is not a new dialog (not an error, not counted).
- A journey that fails any oracle fails its run; the record test requires every run to complete.
- Counts must be identical across runs; timing carries the host load note.
- The harness refuses to run timed while another benchmark or harness process runs.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The harness MUST offer eight Round 4 journeys: start screen offline, Claude connect, local detect,
  announced fallback, AI song, tool loop (MG-611), Studio/Panels tabs and Review page.
- **FR-002**: Every journey MUST drive the real studio window with synthetic input only in its timed part and end with
  oracles over committed state, connection state and mock counters.
- **FR-003**: Every provider and server MUST be a mock (scripted model list, scripted adapter at the factory seam,
  loopback mock server on a random port, never the owner's LM Studio port), labelled as such; no real model is counted.
- **FR-004**: The report MUST carry interaction counts, step error rate and completion rate per journey and the label
  "scripted automation of the UI; not a usability result".
- **FR-005**: A recorded Release report with at least 3 runs MUST be committed and checked in CTest with required
  acceptance conditions (nothing contacted before acceptance; fallback announced once; main unchanged before approval;
  tool loop offered).
- **FR-006**: The counts-only smoke MUST include the Round 4 journeys.
- **FR-007**: A rendered summary MUST say what was measured, the counts and error rates, its limitations, and that no
  human usability result is claimed; a checker MUST keep it in step with the record.
- **FR-008**: Existing journeys, their records and the MG-314 usability baseline MUST stay unchanged unless a
  re-record is justified in writing.

### Key Entities

- **Journey**: id, title, goal, owning feature, timed steps, oracles, acceptance conditions.
- **Run record / report**: schema mg.task.success.v1 (unchanged), counts, outcomes, statistics, host load.

## Success Criteria *(mandatory)*

- **SC-001**: 8 of 8 Round 4 journeys complete in 3 of 3 recorded runs with identical interaction counts.
- **SC-002**: Step error rate is reported for every journey; the recorded value is 0 for every journey.
- **SC-003**: The start-screen offline journey reaches composing in at most 3 primary actions (plan target MG-586).
- **SC-004**: Zero real provider or non-loopback contacts in every journey.

## Assumptions

- The MG-552 harness and report schema are reused; the new journeys register through one new function.
- Mocks: the same seams as the Round 4 integration test (models port factory, adapter builder, detect ports).
- The MG-314 usability baseline covers Round 3 journeys J1..J6 and is not re-recorded (no Round 4 change to them).
- Non-goals: human usability, real providers (MG-607), accessibility checks (MG-608), visual review (MG-609).
