# Feature Specification: Generation specialists' requests carry their role label

**Feature Branch**: `feat/g-theme-findings`

**Created**: 2026-12-21

**Status**: Draft

**Input**: User description: "MG-3843: the form, melody, bass, rhythm and orchestrator specialists, run as generation specialists in the AI song session (MG-614), send provider requests with an empty MG-833 role label. Fill the label so the song's provider records and the role run summary (MG-2826) can name the role. AC-1: each specialist's mock request carries its role label; records and the role summary find the request by label; a planted empty label is caught. Mock providers only."

## Clarifications

### Session 2026-12-21

- Q: Where does the role run summary read the role from, and may the session's saved outcomes change? → A: The summary keeps reading the session's role outcomes, which already fill an empty role from the step's role; only the request label and the provider record gain the role, so session outcomes, logs and summaries stay byte-identical (lead default, autonomous run).
- Q: How is "the role summary finds the request by label" proven? → A: A mock that recognises the cut role by the request label alone (no prompt clue) cuts the bass specialist's first request; the summary must then say "bass: truncated, fallback used".

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every specialist request names its role (Priority: P1)

A person who reads the song's provider record (the MG-833 request journal) after an AI song session sees, for every
request, which role made it. Today the five generation specialists (form, melody, bass, rhythm, orchestrator) leave
that label empty, so their requests cannot be told apart in the record or in the role run summary.

**Why this priority**: the request journal and the spend shown per role are only honest when every request names its
role; this is the whole feature.

**Independent Test**: `core.mg3843_specialist_role_label` runs each of the five generation specialists against a
scripted mock provider and checks the role label on every request the mock receives.

**Acceptance Scenarios**:

1. **Given** an AI song session with a scripted mock provider, **When** each of the five generation specialists asks
   its model, **Then** every request it sends carries its own role name (form_specialist, melody_specialist,
   bass_specialist, rhythm_specialist, orchestrator) as its role label.
2. **Given** a specialist run through the song's recording layer (the MG-833 provider ledger), **When** the request is
   recorded, **Then** the record of that request names the specialist's role, so the record is found by that label.
3. **Given** a session whose bass specialist's first request is cut at its output limit, found by the role label alone
   (no other clue), **When** the role run summary is made, **Then** it says "bass: truncated, fallback used".

---

### User Story 2 - A missing label is caught (Priority: P2)

A maintainer who breaks the label again (a request with an empty role label) sees the check fail and name the request.

**Why this priority**: keeps the fix from regressing silently.

**Independent Test**: the same check plants one request with an empty label among the recorded ones and confirms the
label check reports exactly that request.

**Acceptance Scenarios**:

1. **Given** the recorded requests of a session plus one planted request with an empty role label, **When** the label
   check runs, **Then** it reports one unlabelled request and fails that case.

### Edge Cases

- A role name that is not a generation specialist: no request is sent (unchanged), nothing is labelled.
- A specialist with no fitting track (analysis only): sends nothing, as today.
- A request whose label is already set by its caller keeps that label (the existing MG-833 rule).
- Without a provider (offline session): nothing is sent, and the song, the proposals and every saved output stay
  byte-identical to before.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every provider request made by the form, melody, bass, rhythm and orchestrator generation specialists
  MUST carry the specialist's role name as its MG-833 role label, on the single request and every tool-loop turn.
- **FR-002**: The song's provider record of such a request MUST name the specialist's role.
- **FR-003**: The role run summary MUST be able to attribute such a request to its role by the label alone.
- **FR-004**: The label MUST stay a record label only: never sent to a provider and never part of any hash, so the
  bytes sent, the songs, the proposals and the stored outputs do not change.
- **FR-005**: The check MUST catch a planted request with an empty role label.
- **FR-006**: Tests MUST use scripted mock providers only; zero real provider calls and 0 USD.

### Key Entities

- **Role label**: the name of the role that made a provider request (0..32 printable characters), kept with the
  request and its record only.
- **Provider attempt record**: one request in the song's provider ledger (MG-833), with its role.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the requests the five generation specialists send in the check carry their own role label
  (0 empty labels).
- **SC-002**: For each of the five specialists, at least one provider record names its role.
- **SC-003**: The planted empty label is reported in 1 of 1 planted cases.
- **SC-004**: 0 real provider calls; `core.mg3843_specialist_role_label` and the existing `core.role_run_report`
  and `core.r6_role_request_journalled` pass in the Release build.

## Assumptions

- The five roles are the MG-614 generation specialists of the AI song session; the review specialists (harmony,
  percussion, counterpoint, expression, genre) already set their label and are out of scope.
- The existing MG-2826 check's workaround (finding the bass request by its prompt) may stay; it is not required to be
  removed.
- Predecessor MG-833 is passed; its rule "a label set by the caller wins" is kept.
