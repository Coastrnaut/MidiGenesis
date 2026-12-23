# Feature Specification: Vary, Regenerate and Revise can use a connected local model (MG-4165)

**Feature Branch**: `fix/mg-4165-local-context` (from main; MG-4048 is on main)
**Created**: 2026-12-22
**Status**: Draft
**Input**: Ledger MG-4165 (dependency MG-4048). Scope: "bindContextActions binds only the Claude route, so with a connected
local model the AI actions of the context menu offer only the offline engine, without saying why".

## Checked in the code (2026-12-22)

- The symptom is real and measured: the MG-4048 window test (`everyActionLocal`) connects a local model on a loopback
  port from the start screen; afterwards the context menu's AI actions have no model to offer and nothing is sent.
- The cause in the ledger is not literal: the binding asks for the "Claude" route by name, but the route it builds follows
  the provider the person chose, so a chosen local model is what it tries to build. Why that route is refused for the
  context actions is found first, with a probe in the window test, before any change.
- Confirmed: when no route can be built, the binding throws away the reason, so the menu offers only the offline engine
  and never says why.

## Clarifications

### Session 2026-12-22

- Q: After the local model fails, does the action switch to the offline engine by itself, or does the person choose it? → A: The person chooses it; the action ends with the failure and its reason, offers the offline engine, and an offline result is labelled offline (no switch by itself).
- Q: When Claude is the chosen provider and a local model is also running, which route do the actions use? → A: Only the chosen provider (Claude); a detected local model is not used until the person chooses it.
- Q: Where does the action say what is missing: in the menu entry, in the action window, or both? → A: In the action window's route choice and status line, the place the person picks the route; the menu entries stay as they are.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The three actions use the connected local model (Priority: P1)

A person who connected a model running on their own computer selects notes and chooses Vary, Regenerate or Revise from
the context menu. The action offers the connected local model, and what it makes is stored as a candidate that names the
local model's provider profile.

**Why this priority**: This is the fault: the person connected a model and the actions ignore it.

**Independent Test**: Through the studio window (offscreen) with a stand-in local model on a loopback port: connect it
from the start screen, run each of the three actions once, and read the stored candidates.

**Acceptance Scenarios**:

1. **Given** a song open in the studio and a local model connected, **When** the person opens Vary, Regenerate or Revise
   on a selection, **Then** the connected local model is offered as the route.
2. **Given** that route is chosen, **When** the person creates candidates, **Then** each action stores one candidate,
   the stand-in received the requests, and the candidate names the local model's provider profile.

---

### User Story 2 - Never a paid route in its place; a fallback is announced (Priority: P1)

When the local model is the chosen provider, the actions never send to Claude or any other paid route instead. When the
local model cannot answer (stopped, refused, broken answer), the action says so, and if the person then uses the offline
engine that is announced.

**Why this priority**: The offline-first and no-silent-switch rules of the product.

**Independent Test**: In the same window, with a Claude key also stored: the Claude stand-in receives no request; with
the local stand-in failing, the person sees the failure and no other route is used.

**Acceptance Scenarios**:

1. **Given** a local model chosen and a Claude key stored, **When** any of the three actions runs, **Then** no request
   reaches the Claude route.
2. **Given** the local model fails its answer, **When** the action ends, **Then** the failure is shown, nothing is sent
   again by itself, no other route is tried, and an offline result (if the person asks for one) is announced as offline.

---

### User Story 3 - The menu says what is missing (Priority: P2)

When no model can be used for these actions (none connected, no model chosen, the network mode forbids it), the action
says what is missing instead of silently offering only the offline engine. A local server that does not answer is found
out when the request fails, and that failure is said then (FR-005).

**Independent Test**: Open an action with no model connected, then with a local provider chosen but no model id: each
time the action shows a sentence that names what is missing.

**Acceptance Scenarios**:

1. **Given** no model is connected, **When** the person opens an AI action, **Then** it says that no AI model is
   connected and how to connect one, and offers the offline engine.
2. **Given** a local provider is chosen without a model, **When** the person opens an AI action, **Then** it says that no
   model is selected for the local model.

---

### User Story 4 - Local-only network mode (Priority: P2)

In local-only network mode the actions work with the local model on this computer and nothing leaves the machine.

**Independent Test**: With the network mode local-only, run one action with the loopback stand-in: it answers; the record
of outbound requests names only the loopback address.

**Acceptance Scenarios**:

1. **Given** local-only network mode and a loopback local model, **When** an action runs, **Then** it succeeds and every
   request went to the loopback address.

### Edge Cases

- The person switches from the local model to Claude (or back) while the window is open: the actions follow the new
  choice at once, and an action already running on the old route keeps what arrived and sends nothing more.
- A local model on another computer (not loopback): consent and network rules apply as today; in local-only mode it is
  refused with its reason.
- Locks and a stale reviewed version are refused as today; nothing in the song changes until the person keeps a candidate.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: With a local model connected and chosen, Vary, Regenerate and Revise MUST offer it as their route.
- **FR-002**: Each candidate made through it MUST be stored as today and MUST name the local model's provider profile.
- **FR-003**: When the local model is the chosen provider, the actions MUST NOT send to Claude or any other route; a
  failed answer ends the action with its reason and nothing is sent again by itself.
- **FR-004**: After a failure the action MUST NOT switch to the offline engine by itself; the person chooses it, and an
  offline result MUST be announced as offline (never silent).
- **FR-004a**: The actions MUST use only the chosen provider; a detected but not chosen local model is not used.
- **FR-005**: When no route can be used, the action window MUST say what is missing in its route choice and status line,
  with the same reason the studio uses elsewhere (no model connected, with the way to connect one; no model selected;
  the network mode); the menu entries stay as they are. Whether a local server answers is not checked before sending
  (corrected 2026-12-23 after reader K): a stopped server is still offered as the route, and its reason comes with the
  failed request, which is not sent again (MG-4048).
- **FR-006**: In local-only network mode the actions MUST work with a loopback local model and send nothing elsewhere.
- **FR-007**: Claude and the Claude API route of the actions MUST behave as today.
- **FR-008**: The tests MUST go the person's way through the studio window (offscreen) with a stand-in local model on a
  loopback port, and one planted fault (the context actions bound to Claude only) MUST make the acceptance test fail.

### Key Entities

- **Route of the context actions**: the provider the actions use; it follows the person's chosen provider, with its
  profile, model and, when it cannot be used, the reason.
- **Candidate**: what an action makes; stored before it is shown, naming its provider profile (MG-4048).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 3 of 3 actions offer the connected local model and store 1 candidate each that names its profile.
- **SC-002**: 0 requests reach a paid route while the local model is chosen.
- **SC-003**: In 2 of 2 "nothing usable" situations the action shows a sentence naming what is missing.
- **SC-004**: In local-only mode, 100% of the requests go to the loopback address.
- **SC-005**: The planted fault makes at least one acceptance test fail.

## Assumptions

- The local model is the loopback LM Studio kind the studio already detects and offers (MG-589); no new provider kind.
- The reason texts are the studio's existing ones; no new wording beyond saying it in the action.
- New songs only; no stored data changes.
- The cause of the refused local route is found with a probe before the change; if it lies outside the context actions
  (for example in the connection's route building), the fix is limited to what the actions need and named in the plan.
