# Feature Specification: MG-1291 Present the new recipient before the first send, and offer cloud only explicitly

**Feature Branch**: `feat/spec-ahead-3` (spec directory `1291-mg-1291-privacy-provider-consent-store-and-dialog-musician-present`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: Ledger MG-1291 (CAP-0005; actor musician; artifact consent store and dialog; nearest MG-677, MG-062, MG-179,
MG-576, MG-590). Acceptance: "Switch recipient/model with an existing grant. Before any mock send inspect destination,
model, feature and retention uncertainty. Plant stale old-model disclosure. || Fail local checks. Offer cloud, decline and
observe zero cloud requests. Accept and observe exactly one with the shown scope. Plant implicit fallback."

**Context**: Consent is recorded per provider, destination and model (MG-171). When the musician switches to a recipient
or model they granted earlier, no consent prompt appears, so the first send to it can go out without the musician seeing
again where it goes, which model gets it, for which feature, and how sure MidiGenesis is about the provider's retention.
When the local model check fails (MG-589/MG-590), the studio falls back to offline with an announcement; using the cloud
instead must be the musician's explicit choice, offered with its scope, never an automatic switch.

## Clarifications

### Session 2026-12-22

Autonomous spec-ahead run: documented reversible defaults under the owner's standing authorization (decisions 311 and 323), not owner approvals.

- Q: What is "the local check"? → A: Whether the local model server on this computer answers: the last request to it or
  the MG-590 Retry check said that it could not be reached or did not answer in time. The offer is made when the musician
  asks for AI work the next time, never by itself.
- Q: Which cloud recipient is offered? → A: Only a cloud recipient the musician has already set up in this studio (for
  example a pasted Claude key, MG-587). With none set up, no offer is shown: only the existing offline announcement.
  MidiGenesis never invents a recipient.
- Q: Is an acknowledged disclosure remembered? → A: For this session only; it is never stored. The first recipient of a
  session is presented by the existing accept and consent flow (MG-585, MG-171). Every switch in a session, including one
  after a reopen, needs the new recipient's disclosure. (Corrected during the plan step: the first draft also asked for a
  disclosure on the first recipient of a session, which would add a second prompt to the existing accept flow.)
- Q: What does the uncertainty line say? → A: It always says the facts are as the provider's documentation stated on
  the check date, with the source. When the source does not name this model, it adds "not confirmed for <model>".

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The new recipient is shown before its first send (Priority: P1)

After a switch of recipient or model, the first send to the new one waits until a disclosure built from the new
recipient has been shown: destination, model, feature (what the send is for), and the retention facts with their
uncertainty (source and the date the facts were checked, and that they are not confirmed for this model when the source
does not name it). This holds even when a grant for the new recipient already exists.

**Why this priority**: First acceptance clause; the planted fault shows the old model's disclosure.

**Independent Test**: Grant recipients A and B; use A; switch to B; a mock send is refused until the disclosure for B is
acknowledged; the acknowledged disclosure names B's destination and model; a disclosure naming A is refused.

**Acceptance Scenarios**:

1. **Given** grants for A and B and A in use, **When** the musician switches to B and a send is made, **Then** the send is
   held (nothing sent) until B's disclosure is shown.
2. **Given** B's disclosure was shown, **When** the send is made, **Then** exactly one mock request goes to B.
3. **Given** a switch to B, **When** A's disclosure (the old model) is offered as shown, **Then** it is refused and
   nothing is sent.

---

### User Story 2 - A failed local check offers cloud; only acceptance contacts it (Priority: P1)

When the local model check fails, the studio announces the fallback as today and offers the cloud recipient with its
scope (destination, model, feature, limits). Declining sends nothing to the cloud. Accepting allows exactly the shown
scope: one request for the offered feature to the offered destination and model.

**Why this priority**: Second acceptance clause; the planted fault switches to the cloud without the offer being
accepted.

**Independent Test**: Make the local check fail; decline: 0 cloud requests; repeat and accept: exactly 1 cloud request,
whose destination, model and feature equal the offer; an implicit switch is refused.

**Acceptance Scenarios**:

1. **Given** a failed local check, **When** the musician declines the cloud offer, **Then** 0 cloud requests are made and
   the studio stays offline with the fallback announced once.
2. **Given** a failed local check, **When** the musician accepts, **Then** exactly 1 cloud request is made with the shown
   scope; a second request needs a new decision.
3. **Given** a failed local check and no answer, **When** a send is attempted, **Then** nothing goes to the cloud.

---

### User Story 3 - The window shows the disclosure and the offer (Priority: P1)

The studio window shows the disclosure before the first request to another recipient and the cloud offer after the local
model could not be reached, keyboard reachable and readable by a screen reader, and passes the musician's answer to the
same rules. Every request of the window follows it: planning a song from the start screen or the compose dialog, changing
a marked part, an AI verb, a composer session and the connection check.

**Why this priority**: Without it the rules would exist but no person would see the text the acceptance asks to inspect.

**Independent Test**: In an offscreen window with scripted mock recipients, both with recorded consent: switch the model
and ask; the question names the new model; "Do not allow" sends nothing; "Allow" sends one request.

**Acceptance Scenarios**:

1. **Given** recorded consent for two models and one of them in use, **When** the musician switches to the other and asks
   for AI work, **Then** the question names the new destination, model, feature and retention uncertainty before anything
   is sent, and "Do not allow" sends nothing and leaves the recorded consent as it was.
2. **Given** the local model could not be reached and a Claude connection is set up, **When** the musician asks for AI
   work again, **Then** Claude is offered with its scope; No sends nothing there and tries the local model again; Yes
   sends exactly one request and leaves the AI settings as they were.

### Edge Cases

- Switching back to A after B also needs A's disclosure again before its next send.
- A cloud recipient without a grant still needs consent first (MG-486); the offer never records consent by itself.
- An uncertain request is never resent automatically (MG-585). The accepted request counts as the one send whether it
  succeeds or fails, so another try needs a new decision.
- The offer is not repeated for the same failure in the same session after a decline (no nagging); a new failure offers
  again.
- Offline mode chosen by the musician: no offer is shown.
- No cloud recipient set up: no offer, only the offline announcement.
- After a reopen nothing acknowledged is remembered; the next switch shows its disclosure again.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: After a switch of recipient (provider and destination) or model, every send to the new recipient MUST be
  refused, with nothing sent, until a disclosure built from the new recipient has been acknowledged in this session.
- **FR-002**: The disclosure MUST state destination, model, feature and the retention facts with their source, check date
  and an uncertainty line; it MUST be built at the time of the switch from the new recipient, never reused.
- **FR-003**: A disclosure whose destination or model differs from the current recipient MUST be refused as stale.
- **FR-004**: An existing grant MUST NOT skip FR-001; FR-001 adds to consent (MG-486) and never replaces it.
- **FR-005**: When the local model could not be reached (the last request or the MG-590 Retry check) and a cloud recipient
  is already set up, the cloud MUST only be offered (with none set up, or with the studio kept on this computer, no
  offer), with its scope (destination, model, feature, limits); no cloud contact before the musician accepts.
- **FR-006**: Declining MUST give 0 cloud requests; accepting MUST allow exactly one request matching the shown scope (destination, model and feature equal to the offer;
  output limit no larger than shown);
  further requests need a new decision.
- **FR-007**: An automatic or implicit switch to the cloud MUST stay refused (`offer.switch_refused`, MG-585).
- **FR-008**: The window MUST present the disclosure and the offer and pass the answer through the same rules, on every
  way the window sends a request to a provider. A refused disclosure MUST leave recorded consent unchanged. The provider
  handed out for an accepted offer MUST itself refuse a second request.
- **FR-009**: No provider calls or spend in tests (mock providers only; mocks never count as real models); no silent
  fallback or switch; consent before the first call; stored projects and stored offer choices replay unchanged; no metric
  or registry row (decision 325).
- **FR-010**: Test `backlog.mg_1291.ac01_switch_disclosure_cloud_offer` MUST cover US1 and US2 and fail for both planted
  faults: a stale old-model disclosure accepted, and an implicit fallback to the cloud. Test `test_ai_connection_e2e` MUST
  cover US3.

### Key Entities

- **Send disclosure**: destination, model, feature, retention facts, retention source, check date, uncertainty line.
- **Cloud offer**: the failed local check's reason, the offered recipient and model, feature, limits, answer.

## Success Criteria *(mandatory)*

- **SC-001**: 0 requests reach a new recipient before its disclosure is acknowledged (in 100% of switches tested).
- **SC-002**: A declined offer gives 0 cloud requests; an accepted offer gives exactly 1, with 3 of 3 scope fields equal
  to the offer.
- **SC-003**: Both planted faults fail the test.

## Assumptions

- "Feature" is the name of what the send is for (the verb or role task), as the request already carries.
- Retention facts come from the existing retention disclosure of the provider kind (MG-179).
- The Claude Code backend and the request preview of the AI verbs show the whole outbound text before every send
  (MG-3588, MG-3589) and need no second disclosure.
- Built whole; no split.
