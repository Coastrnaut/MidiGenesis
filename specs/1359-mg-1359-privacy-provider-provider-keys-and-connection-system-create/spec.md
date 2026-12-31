# Feature Specification: MG-1359 Free-text requests go to the local model first

**Feature Branch**: `feat/spec-ahead-3` (spec directory `1359-mg-1359-privacy-provider-provider-keys-and-connection-system-create`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-1359 (CAP-0073, system): route a free-text request to the local model first: free-text
requests go to the local model unless the person chooses otherwise (fail: routing free text to cloud by default)."

**Context**: The person's typed song description (the free-text brief) goes to whatever AI the studio is connected to.
The start-screen connection journey (MG-585, MG-589, MG-828) already looks for a model on this computer first, offers it
first, and connects to Claude only when the person picks it; the stored provider starts as offline.
What is missing is a named acceptance proof that a free-text request can never reach the cloud by default, guarding
this behaviour against regressions. This feature adds that proof and changes no behaviour, unless the proof uncovers a
path that breaks the rule.

## Clarifications

### Session 2026-12-22

Autonomous spec-ahead run: documented reversible defaults under the owner's standing authorization (decisions 311 and 323), not owner approvals.

- Q: Which free-text requests does the rule cover? → A: The song description (brief prompt) sent by the AI song flow
  after the start-screen journey, the one path that sends the person's typed text today; role tasks routed by the role
  routing table follow the person's per-role choices and are out of scope (FR-002).
- Q: Does "found" mean a model that is loaded, or any running server? → A: What the existing local detection reports as
  found (a loaded language model, embedding models excluded, MG-589); "not ready" is the none-found path (scenario 3).
- Q: Must the proof contact a real loopback server? → A: A scripted stand-in on the loopback address that records every
  request; the Claude stand-in records contacts, so "0 contacts" is counted, not inferred (SC-001).
- Q: What if the proof finds a path that breaks the rule? → A: Fix that path in the same feature; the fix lives in the
  studio window code (a studio-window change), reported as such.

### Session 2026-12-30

The sentences of research's outside read of 2026-12-25 (ledger notes, group PKK), checked against main.

- Q: What does Enter do in the question about the local model? → A: Nothing: it chooses neither the local model nor Claude. Research's sentence said that Enter takes the local model, except where that would end or switch off Claude Code
  (MG-4279). MG-4864 (ruling 299) came after it: Enter never agrees to a model or to a change of the network mode. The local model is still offered first, and in no case does Enter or Esc choose Claude.
- Q: How is the failure of the local model tested? → A: "Let the local stand-in answer HTTP 500 to the second plan request; the song page announces the fallback, no offline song is made before the person asks for it, the stored provider is
  still the local model, and Claude has 0 contacts. The session's offer mode is not checked."
- Q: What if the test fails without a planted fault? → A: "First check the test against MG-4279 and MG-1291; product code changes only if text reached Claude without a choice." This replaces the last answer of 2026-12-22.
- Q: Which requests does the acceptance name? → A: "The song description sent from the song page", in place of "free-text requests".

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Local first, cloud only by choice (Priority: P1)

A person with a local model running and Claude available chooses "Compose with AI", takes the local model that is offered first, and types a
song description. The request goes to the local model; nothing reaches the cloud.

**Why this priority**: Sending private text to a cloud service without a choice breaks the offline-first promise.

**Independent Test**: The studio window with a scripted local model on this computer and a scripted Claude stand-in that
records every contact; the person takes the model that is offered first; the brief request lands at the local stand-in and the Claude
stand-in records zero contacts.

**Acceptance Scenarios**:

1. **Given** a local model is found and Claude is available, **When** the person takes the local model that is offered first, **Then** the
   connection is the local model and the free-text request is sent only to it.
2. **Given** the same, **When** the person picks "Connect Claude instead" and completes the Claude connection with consent,
   **Then** the free-text request goes to Claude (the person chose otherwise).
3. **Given** no local model is found, **When** the journey continues, **Then** nothing is sent to Claude until the person
   supplies a key and confirms; with no confirmation the studio stays offline and says so.
4. **Given** a fresh settings file, **When** the studio starts, **Then** the stored provider is offline (never Claude).

### Edge Cases

- A project or settings file that already stores Claude as the person's choice: kept unchanged (that is the person's
  earlier choice; no migration to local).
- A local model that is found but fails on the first request: announced fallback to offline, never a silent switch to
  Claude.
- The person cancels the local offer: the session returns to its earlier state; nothing is contacted.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When a local model is found, the journey MUST offer it first, and taking it MUST connect the local model.
  Enter and Esc MUST NOT choose Claude; since MG-4864 they choose nothing.
- **FR-002**: A free-text request MUST be sent to a cloud provider only after the person explicitly chose that provider
  and consent is recorded.
- **FR-003**: A new settings file MUST store offline as the provider.
- **FR-004**: A failure of the local model MUST never be followed by an automatic switch to a cloud provider; the
  fallback is announced and offline.
- **FR-005**: A stored earlier choice of a cloud provider MUST be kept unchanged.
- **FR-006**: The proof MUST use scripted stand-ins only: no real model, zero outbound connections, no spend; stand-ins
  never count as real models.

### Key Entities

- **Free-text request**: the person's typed song description sent to the connected AI.
- **Offered first**: the question about the local model comes before anything about Claude. Claude is a separate button in it, never the one that Enter takes.
  How a test tells it apart: after "Compose with AI" the open window is the question about the local model, no window about Claude is open, and the button of Claude is not the default one.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: When the person takes the model that is offered first, 0 contacts reach the cloud stand-in and 1 free-text request reaches the local
  stand-in.
- **SC-002**: A planted change that gives Claude the Enter key, or that opens Claude before the local search, makes
  the proof fail.
- **SC-003**: Stored settings with a cloud choice read back unchanged (0 changed fields).

## Assumptions

- The behaviour is on main (start-screen journey); the work is the proof and any fix it uncovers. About 1-1.5 h.
- The proof runs in the studio window test harness (offscreen); it is a studio-window test, not a product change in the
  window code unless a fix is needed.
