# Feature Specification: MG-2515 Show and announce a changed role model before sending

**Feature Branch**: `feat/r7-g009-privacy` (spec folder `2515-mg-2515-extends-mg-455-proposal-detail-privacy-provider-consent-or-s`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2515 (extends passed MG-455 proposal detail). AC-1: show changed role model before sending @ send-preview (backlog.r8_242.ac01). AC-2: announce role model change before send @ studio-screen (backlog.r8_242.ac02). Sources CX013-0112, RR05-0022."

**Dependency**: MG-455 (proposal detail: the role, provider profile and model recorded for a stored proposal), MG-505
(revision request and its exact payload preview), MG-483 role configuration (the provider profile and model each role
uses now).

## Clarifications

### Session 2026-12-22

- Q: What does "role order" mean for the announcement? → A: The order of the role list the caller passes (the studio's role list); roles not in the list are ignored.
- Q: Does a model-label difference only in letter case count as a change? → A: Yes: labels are compared exactly as recorded, because a different label may be a different model.
- Q: Is the announcement given for roles configured offline whose latest proposal was offline too? → A: No: same profile and model means no line.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See that a revision goes to a different model (Priority: P1)

A musician opens a bass proposal made by "Claude (opus)" and asks for a revision through a provider. Since then they
switched the bass role to a local model. Before anything is sent, the send preview says: "Model change for bass: this
proposal was made by <profile> (<model>); this request goes to <profile> (<model>)." With no change, the preview has no
such line.

**Why this priority**: the constitution forbids a silent switch between providers; a revision quietly going to another
model than the one the person judged is such a switch from their point of view.

**Independent Test**: Build a proposal detail and a revision request for a different profile or model; the preview has the
change line naming both; for the same profile and model it has none; a planted reverted preview (no change line) is caught.

**Acceptance Scenarios**:

1. **Given** a proposal made by profile A, model "m1", **When** the revision request goes to profile A, model "m2",
   **Then** the preview's first line names both models and the role.
2. **Given** a proposal made by profile A, **When** the request goes to profile B, **Then** the line names both profiles.
3. **Given** a proposal made by a scripted mock, **When** the request goes to a real provider (or the reverse), **Then** the
   line says which side is the scripted mock.
4. **Given** the same profile, model and mock flag, **When** previewed, **Then** there is no change line.
5. **Given** an offline revision (no provider), **When** previewed, **Then** there is no change line (nothing is sent).

### User Story 2 - Be told before sending that a role now uses another model (Priority: P2)

Before the musician sends anything for a role, the studio announces each role whose configured profile or model differs
from the one that made that role's latest proposal: one line per changed role, in role order.

**Independent Test**: Proposals for three roles and a configuration that changes two of them give exactly two lines; a role
with no proposal gives none; a planted reverted announcement (empty) is caught.

**Acceptance Scenarios**:

1. **Given** bass and drums configured to new models and melody unchanged, **When** announced, **Then** two lines, bass
   then drums, each naming the old and new profile and model.
2. **Given** a role with no stored proposal, **When** announced, **Then** no line (there is nothing to compare).
3. **Given** a role with several proposals, **When** announced, **Then** the comparison uses its latest proposal (by
   creation time, then record hash).

### Edge Cases

- A role configured offline whose latest proposal came from a provider: the line says the role now runs offline and nothing
  will be sent for it.
- Model labels are shown as recorded; an empty model reads "no model recorded"; a scripted-mock side reads
  "<profile> (<model>, scripted mock)"; an offline side reads "offline".
- Offline to offline is no change, whatever model label each side carries: the product records offline proposals as
  profile "offline" with model "native" (native corrections and revisions) while an offline role configuration carries
  no model, so both sides offline (and not a scripted mock) compare equal (review 2026-12-22).
- The full-song workflow records a provider part with the placeholder labels profile "provider" and model "provider"
  (and "mock"/"scripted-mock" for a scripted mock): the placeholder pair means the real profile and model were not
  recorded, so the side reads "a provider whose profile and model were not recorded" and a change is announced (it may be
  the same model; the person cannot tell from the record).
- No line ever includes request text, keys or provider replies.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST compare a proposal's recorded provider profile, model and mock flag with those of the request
  about to be sent, and produce a change line when any differs.
- **FR-002**: The revision send preview MUST put the change line first, before the payload size and hash, and MUST show
  nothing extra when nothing changed or the route is offline.
- **FR-003**: The system MUST produce one announcement line per role whose configured profile or model differs from that
  role's latest proposal, in the order of the caller's role list, and none for roles without proposals. Labels compare exactly (case included).
- **FR-004**: Nothing is sent, switched or resent by these functions; they only describe.
- **FR-005**: CTests `backlog.r8_242.ac01` (US1) and `backlog.r8_242.ac02` (US2) MUST prove the stories on synthetic
  records (no provider, no network) and catch a planted fault each (MG-455 behaviour reverted: no change line), printing
  `planted fault (...): caught`.

### Key Entities

- **Role model change**: role, from (profile, model, mock), to (profile, model, mock), text.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 5 of 5 US1 scenarios give the expected line or its absence.
- **SC-002**: 3 of 3 US2 scenarios give exactly the expected lines in order.
- **SC-003**: Both planted faults are caught (2 of 2).

## Assumptions

- The studio screen showing the announcement is a split for the studio window slot; this feature delivers the text it shows.
- A role's configuration records a provider profile and a model but no scripted-mock flag, so the announcement (FR-003)
  compares profile and model only; the proposal's side still says "scripted mock" when it was one.
- The revision request's existing records, payload and consent gate are unchanged.
