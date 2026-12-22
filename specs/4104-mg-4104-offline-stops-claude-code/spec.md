# Feature Specification: Offline stops Claude Code (MG-4104)

**Feature Branch**: `fix/mg-4104-offline-claude-code`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Found while specifying MG-4071 (inventory row "Claude Code route"); confirmed by the lead in the code: the studio's
Claude Code route never reads the network mode, so choosing Offline does not stop it, not even after a restart.

## Clarifications

### Session 2026-12-22

- Q: Should a window that has never stored a network mode (the default reads as Offline) stop Claude Code? → A: No; only a stored Offline stops it, so existing Claude Code users keep the old route (binding rule: a missing stored field takes the old route); whether choosing Claude Code should store a mode is left to the owner (FR-006).
- Q: Does Local only stop Claude Code? → A: Not in this feature; only Offline (the lead's scope). Named for the owner (Edge Cases).
- Q: Where is the mode read, once at start or at every send? → A: At every send start (prepare, Send, the factory arm and resolvers), from the settings file, so a restart or another window is covered (FR-001..003, FR-007).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Offline stops Claude Code before anything is shown or started (Priority: P1)

The person uses Claude Code (subscription) as the studio's AI and chooses Models > Network mode "Offline (no network)". Compose
and the AI verbs refuse before the send preview opens, a preview opened earlier refuses at Send, and the factory view refuses
before it plans. No Claude Code program is started. The refusal names `net.offline` and says how to go online again.

**Why this priority**: the person's explicit "no network" choice is ignored today by a route that sends prompts off the computer.

**Independent Test**: an offscreen studio window with the stand-in claude program: store Local only, connect the route, make a
preview, choose Offline in the Models panel; prepare, the verb transport, Send of the earlier preview and the factory arm each
refuse `net.offline`; the stand-in is started 0 times.

**Acceptance Scenarios**:

1. **Given** Claude Code is chosen and connected and Offline is chosen, **When** compose or a verb asks for a send, **Then** it is
   refused with `net.offline` before any preview and no program starts.
2. **Given** a preview was made before Offline was chosen, **When** the person presses Send, **Then** it is refused with
   `net.offline` and no program starts.
3. **Given** Offline is chosen, **When** the factory view plans a batch on Claude Code, **Then** the arm is refused with
   `net.offline` and nothing is planned or started.
4. **Given** any of these refusals, **Then** its text says to choose Local only or Approved remote in Models > Network mode to use
   Claude Code again.

---

### User Story 2 - A running Claude Code program is ended (Priority: P1)

A Claude Code send is running when the person chooses Offline. The program is ended at once; the send reports it as cancelled,
what already arrived is kept by the send's record, and nothing is resent.

**Independent Test**: the stand-in hangs; choosing Offline ends the send within 10 seconds with run end "cancelled"; the program
was started once.

**Acceptance Scenarios**:

1. **Given** a running send, **When** Offline is chosen in the Models panel, **Then** the send ends within 10 seconds, is recorded
   as cancelled, and the program count stays 1.

---

### User Story 3 - A window that never stored a network mode keeps today's behaviour (Priority: P2)

Choosing Claude Code in AI settings stores no network mode. A window whose settings hold no network mode keeps the old route
(binding rule: a missing stored field takes the old route), so existing Claude Code users are not cut off by a default they never
chose.

**Acceptance Scenarios**:

1. **Given** no network mode is stored, **When** compose prepares a send, **Then** the preview is prepared as before.

### Edge Cases

- An invalid stored mode loads as Offline and is refused (the conservative reading).
- Adding or removing a host or a LAN server in the Models panel stores the whole network settings, the shown mode included;
  with nothing stored that is Offline, so Claude Code then refuses. Accepted by the lead (2026-12-22: it errs towards not
  sending, and the refusal says so and how to go online again); MG-4110 owns "a changed host does not store a mode nobody chose".
- Local only and Approved remote do not refuse Claude Code (unchanged); whether Local only should also stop it is left to the
  owner (named in the report).
- The command line and tests that build a route without a studio window have no check (old route).
- A running factory batch on Claude Code is not ended by choosing Offline here (its routes are built per batch outside the
  studio route); new batches and new sends are refused. Named for MG-4105.
- The refusal never switches to another provider or to the offline planner by itself.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: While the window's stored network mode is Offline, preparing a Claude Code send (compose and the verbs) MUST be
  refused with `net.offline` before any preview, and no program starts.
- **FR-002**: Sending a preview made earlier MUST be refused with `net.offline` while Offline is stored; no program starts.
- **FR-003**: The factory view's Claude Code arm and its route resolvers MUST refuse with `net.offline` while Offline is stored.
- **FR-004**: Choosing Offline in the Models panel MUST end a running Claude Code send; it is recorded as cancelled, what arrived is
  kept, nothing is resent.
- **FR-005**: The refusal text MUST say how to go online again (Models > Network mode: Local only or Approved remote).
- **FR-006**: A window with no stored network mode MUST keep the old route.
- **FR-007**: The check is one small function, called where a send begins (prepare, Send, the factory arm and resolvers); the
  usage-reader code of the route is not touched.
- **FR-009**: Picking a network mode entry in the Models panel MUST store it even when that entry is already shown (with
  nothing stored the panel shows Offline; picking Offline there stores Offline and Claude Code then refuses `net.offline`).
- **FR-008**: Tests use the stand-in program only (never the real one), no key and no network; a planted fault (the mode not read)
  is caught.

### Key Entities

- **Stored network mode**: `network/mode` in the window's settings file (offline, local, remote); absent when never stored.

## Success Criteria *(mandatory)*

- **SC-001**: With Offline stored, 4 of 4 entry points (prepare, verb transport, Send of an earlier preview, factory arm) refuse
  `net.offline` and the stand-in is started 0 times.
- **SC-002**: A running send ends within 10 seconds of choosing Offline, recorded cancelled, 1 program start in total.
- **SC-003**: With no stored mode, prepare succeeds (1 of 1).
- **SC-004**: The planted fault (the mode not read) is caught.
- **SC-005**: With a fresh settings file, picking the shown Offline entry once makes Claude Code refuse `net.offline` (1 of 1).

## Assumptions

- The Models panel's change signal is the one that already reaches ProjectHeaderBar and Provider Studio (MG-4071 uses it too).
- Open point, MG-4110 network-mode-shown-as-it-works (lead, 2026-12-22): with nothing stored and Claude Code chosen the panel
  shows Offline although Claude Code still sends; what the panel shows then is MG-4110's. The send preview does not yet say
  that no network mode is chosen (it is not a one- or two-line change in the preview).
- Order deviation: the code and test were committed (d0405f8a6c) before this spec, to use a running build window.
- MG-4104 sits on top of MG-4071 on the same branch history; MG-4071's tip does not contain it.
