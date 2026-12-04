# Feature Specification: Start-screen connection: explain local detection, cancel restores the offer

**Feature Branch**: `feat/mg-828-start-screen-connection`

**Created**: 2026-12-04

**Status**: Draft

**Input**: User description: "MG-828 (R6-252) Start-screen connection: explain local detection, cancel restores the offer. Why: theme T33 (End-user reliability); informs paper reasons C10-R1, C11-R2 (inventory.md; moves no claim reason). Who: the person using the MidiGenesis studio GUI. Behaviour: the person sees why the local model was not offered, and Cancel leaves the session exactly as it was. Acceptance scenarios: with a scripted detect runner returning each non-Found state the Connect Claude dialog's status text contains that state's sentence and an Open AI settings button; cancelling the real studio flow (not a mock flow) leaves onlineOffer().mode() equal to its value before the flow and the start-screen state text starting with 'Not connected'; zero outbound connections in both tests; tests named here pass. Failure that must be detectable: A non-Found detection opens the key dialog with an empty status, or Cancel leaves the policy Accepted."

## Background

The RP-178 end-user bug audit (`docs/lab/eng-support/bug-audit/area-1-first-run.md`) found two major first-run defects
in the "Compose with AI" connection journey of the studio:

- **F1-01**: when the person presses Compose with AI, the studio looks for a model on this computer first. When that
  look-up finds no usable model (no server, no chat model loaded, several models, a token needed, or an answer that is
  not a compatible server), the studio goes straight to the paid Claude key step and never says why. A person who
  wanted the local model may paste a paid key without knowing the local model only needed a small fix.
- **F1-02**: when the person cancels the connection journey, the session stays marked as "accepted" for a provider the
  person declined, and the start screen keeps saying "Connecting to ..." although nothing is connecting.

This feature fixes both. It contacts no provider and changes no offline behaviour.

## Clarifications

### Session 2026-12-04

- Q: Does any test contact a provider? → A: No: scripted detect runners and a scripted Claude connect only.
- Q: Why not reuse the existing start-screen test `test_start_screen::cancelledFlowChangesNothing`? → A: It uses a mock flow that never accepts anything, so it cannot see F1-02; the new test drives the real studio flow (FR-005, `gui.r6_connect_cancel_restores_offer`).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The person sees why the local model was not offered (Priority: P1)

A person presses Compose with AI. The studio looks for a model on this computer and finds none that is ready. The
Connect Claude step that follows says, in one sentence, what the look-up found (for example "The local server has no
chat model loaded. Load one in LM Studio and detect again.") and offers two ways out next to the key field: Open AI
settings (to fix the local model) and Compose offline. The person is never sent to a paid key without a reason.

**Why this priority**: Without the sentence, a person who wanted the free local model may spend money on Claude.

**Independent Test**: `gui.r6_connect_local_not_ready_explained` drives the real studio connection with a scripted
look-up for each not-ready result and reads the Connect Claude step.

**Acceptance Scenarios**:

1. **Given** a studio window whose local look-up is scripted to report "no server", **When** the person presses Compose with AI, **Then** the Connect Claude step's status line contains the no-server sentence, and an "Open AI settings" button and a "Compose offline" button are visible with screen-reader names.
2. **Given** the same window, **When** the scripted look-up reports each of "no chat model", "several models", "token required" and "malformed answer" in turn, **Then** the status line contains that result's own sentence each time (never empty, never another result's sentence).
3. **Given** the Connect Claude step shows a local-look-up sentence, **When** the person chooses Compose offline, **Then** the step closes, the session is offline with the usual offline announcement, and no provider was contacted.
4. **Given** the Connect Claude step shows a local-look-up sentence, **When** the person chooses Open AI settings, **Then** the step closes, the AI settings open, and the session is as it was before Compose with AI (not accepted).
5. **Given** a local look-up that finds a ready model, **When** the person presses Compose with AI, **Then** the local-model offer appears as before (no change to the found path).

---

### User Story 2 - Cancel leaves the session exactly as it was (Priority: P1)

A person presses Compose with AI (on the start screen or with File > Connect AI) and then cancels, either in the
Connect Claude step or in the local-model offer. The session returns to exactly the state it had before: the online
offer is in the same mode with the same provider, the start screen says "Not connected" when it said so before, and
the Claude key check (Retry, Test key) is not unlocked by the cancelled journey.

**Why this priority**: The owner rule MG-585 says nothing is accepted until the person accepts; a cancelled journey
must not leave an acceptance behind.

**Independent Test**: `gui.r6_connect_cancel_restores_offer` drives the real studio flow (not a mock flow) and cancels.

**Acceptance Scenarios**:

1. **Given** a fresh studio session whose online offer is "offered" and a scripted look-up reporting "no server", **When** the person presses Compose with AI on the start screen and cancels the Connect Claude step, **Then** the online-offer mode equals "offered" again, the start-screen state text starts with "Not connected", and the Claude key check still refuses with "not accepted".
2. **Given** a scripted look-up reporting a ready local model, **When** the person cancels the local-model offer, **Then** the online-offer mode and provider equal their values before the journey.
3. **Given** a session that was offline before the journey, **When** the person starts File > Connect AI and cancels, **Then** the session is offline again with no new announcement.
4. **Given** either test, **When** it ends, **Then** zero outbound connections were made: the scripted look-up ran, the scripted Claude model list was never asked, and no provider chain was built.

---

### User Story 3 - Withdrawing an acceptance in the policy (Priority: P1)

The online-offer policy of the Qt-free core gains a "withdraw" step: given the state recorded before a connection
journey, it returns to that state (mode, provider and stored choice) without making an announcement, and refuses when
the journey already connected or already fell back offline (those have their own outcome).

**Why this priority**: The studio fix depends on it, and the rule must hold in the Qt-free core for every front end.

**Independent Test**: `core.r6_online_offer_withdraw` runs on the Qt-free core.

**Acceptance Scenarios**:

1. **Given** a policy in "offered" mode, **When** a state is recorded, a provider is accepted and the acceptance is withdrawn, **Then** mode is "offered", no provider is set, the stored choice is the previous one and no announcement was added.
2. **Given** a policy in "offline", "fallback" or "connected" mode with a provider, **When** a state is recorded, another provider is accepted and withdrawn, **Then** mode, provider and choice equal the recorded ones and the announcement count is unchanged.
3. **Given** two acceptances in one journey (a local search, then Claude), **When** the journey is withdrawn, **Then** the state before the first acceptance returns.
4. **Given** a policy that connected or fell back after the recorded state, **When** withdraw is asked, **Then** it is refused with the code `offer.not_accepted` and nothing changes.
5. **Given** a recorded state that is inconsistent (accepted or connected without a provider), **When** withdraw is asked, **Then** it is refused with `offer.invalid_snapshot` and nothing changes.

### Edge Cases

- The look-up itself cannot start (another look-up running): the Connect Claude step opens without a look-up sentence, as today; nothing is contacted.
- The look-up reports "cancelled" or "consent required": the step shows that result's sentence too (every not-ready result gets its sentence).
- The person presses Connect in the Connect Claude step and the check fails: unchanged (announced offline fallback, never silent); this feature changes only the cancel and the two new choices.
- Cancel after an earlier successful connection (File > Connect AI while connected): the earlier connection and its provider return.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When the local look-up of Compose with AI ends with any result other than "found", the Connect Claude step MUST show that result's fixed sentence in its status line before the person types anything.
- **FR-002**: In that case the Connect Claude step MUST offer an "Open AI settings" choice and a "Compose offline" choice next to the key field, each with a keyboard path and a screen-reader name; neither contacts a provider. The key field and Connect keep working as before (the sentence never blocks the Claude path).
- **FR-003**: "Compose offline" MUST end the journey, restore the pre-journey state and then choose offline through the normal offline path (one announcement, never silent).
- **FR-004**: "Open AI settings" MUST end the journey, restore the pre-journey state and open the AI settings.
- **FR-005**: The studio connection journey MUST record the online-offer state at its start and, when the person cancels (Connect Claude step or local-model offer), restore it through the core withdraw step, with no announcement.
- **FR-006**: A cancelled journey MUST also restore whether Claude counts as accepted for the key check (Retry, Test key) to its value before the journey.
- **FR-007**: After a cancelled journey that started from "offered", the start screen and File > Connect AI status MUST read "Not connected ...", never "Connecting to ...".
- **FR-008**: The Qt-free core online-offer policy MUST provide record-state and withdraw steps with the behaviour and refusal codes (`offer.not_accepted`, `offer.invalid_snapshot`) of User Story 3; mg_core stays Qt-free.
- **FR-009**: Neither change contacts any provider; tests use scripted look-ups and a scripted Claude model list only, and assert zero outbound connections.
- **FR-010**: The tests `gui.r6_connect_local_not_ready_explained`, `gui.r6_connect_cancel_restores_offer` and `core.r6_online_offer_withdraw` MUST be registered in ctest and pass in the Release build; the GUI tests run offscreen with a timeout.

### Key Entities

- **Online-offer state**: mode (offered, accepted, connected, offline, fallback), the provider in use and the stored choice; recorded at the start of a journey.
- **Local look-up result** (called "detection result" in the plan): one of found, no server, no chat model, several models, token required, malformed answer, consent required, not allowed, cancelled; each with a fixed sentence.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For 5 of 5 not-ready look-up results named in the acceptance scenarios (no server, no chat model, several models, token required, malformed), the Connect Claude status line contains that result's sentence and both choices are visible (`gui.r6_connect_local_not_ready_explained`).
- **SC-002**: After Cancel, the online-offer mode equals its pre-journey value in 100% of the tested journeys and the start-screen state text starts with "Not connected" (`gui.r6_connect_cancel_restores_offer`).
- **SC-003**: 0 outbound connections in both GUI tests: 0 model-list requests, 0 provider chains built.
- **SC-004**: The withdraw step passes every case of User Story 3, including both refusals, on the Qt-free core (`core.r6_online_offer_withdraw`).
- **SC-005**: Evidence `.autonomy/evidence/MG-828/connection-flow.md` records command, exit code, log sha256 and revision of the named-test run.

## Assumptions

- The fixed sentences are the existing local look-up sentences of the studio; this feature adds none.
- A failed Connect (key refused or Claude unreachable) keeps today's announced fallback; Claude stays accepted there because the person pressed Connect (MG-590 Retry depends on it).
- Existing start-screen and connection tests stay green.
- Out of scope: Debug builds, provider calls, the paper, the ledger, the evidence index and the owner review.
