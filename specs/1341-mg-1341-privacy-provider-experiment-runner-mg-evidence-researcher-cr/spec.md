# Feature Specification: Optional experiment arm on a host-supplied backend (MG-1341)

**Feature Branch**: `feat/spec-ahead-1` (spec directory `1341-mg-1341-privacy-provider-experiment-runner-mg-evidence-researcher-cr`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-1341 (CAP-0055; units R-IDEA-1131, R-IDEA-2116, NA-0732, NA-0837), experiment runner (mg_evidence), actor
researcher, capability create, class privacy-provider-consent-spend; started under owner decisions 311 and 323.
Acceptance (three parts): (1) host-injected fixture endpoints exercised through the normal studio command; an unavailable
optional backend reports not-run and cannot change the default offline pass; planted fault: a mock relabelled live.
(2) Host injection gives a named backend in the session and a wire receipt; no host-supplied client gives a typed
unavailable; planted fault: a direct command-line bypass of consent. (3) Selecting the same optional arm keeps its route
and label; the default test path stays deterministic and offline with no external communication.

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: How does a researcher select a host backend on the command line? → A: `--provider host:<name>`, beside the existing
  `offline`, `mock:<file>` and `replay:<file>` forms; the provider class shown is `host`.
- Q: How is a host route's spend reserved? → A: The supplied client declares its worst-case cost per call (0 for a
  fixture); a client with no declaration is refused before sending (`studio.provider.price_unknown`), so the budget
  reservation never guesses.
- Q: Can consent for a host backend be recorded when the host does not supply it? → A: No; `studio consent record --scope
  host:<name>` is refused with `studio.provider.host_unavailable` unless the running host supplies that backend.
- Q: Where is the wire receipt kept? → A: In the run manifest the command already prints (`wire_receipt` object) and in
  the existing budget ledger entry; no new file is written.
- Q: How does the arm check decide the default arm's verdict? → A: `pass` when every default-arm cell's outcome is pass,
  `fail` when any is fail, `incomplete` otherwise; it computes the verdict twice (all cells, and default-arm cells only)
  and refuses (`default_changed`) if the two differ.

## Researcher and operator boundary

A researcher **creates** an optional arm: names it, names the backend it needs, and marks it optional. Running that arm
against a real model (a live backend supplied by a host on the owner's machine, with consent and budget) is operator
work on a consented lane and is never done by an agent. This feature delivers the agent-doable part: the host seam
through which a backend is supplied, the labels and receipts that make its route visible, the consent rule that cannot be
skipped, the arm check in the experiment runner, and tests that use in-process fixture endpoints only. No test or agent
step reaches a real model or the network.

## Background

The studio command line today knows three provider routes: offline (default), an in-process mock and a replay of a
recorded session; anything else ("claude", "cloud", "local") is refused because the command-line library has no network
code. Researchers want arms whose backend is supplied by the program hosting the studio commands (for example a host
that owns a network client, or a test host that serves fixture answers), without the studio library gaining network
code and without such an arm ever being able to change the result of the default offline arm.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An optional arm runs on a host-supplied backend through the normal command (Priority: P1)

The researcher's experiment defines an optional arm that names a host backend. When the host supplies a client for that
name, the arm's cells run through the same studio provider command as every other route (consent, budget, one call, no
retry), and each result says which backend served it.

**Why this priority**: acceptance part 1 and 2; the arm must run through the normal command, not a side door.

**Independent Test**: a test host supplies a fixture backend named `fixture-a` that answers in-process; the normal
studio provider command with that backend selected, after consent, produces an answer, a session record naming
`fixture-a`, and a wire receipt; the fixture saw exactly one request.

**Acceptance Scenarios**:

1. **Given** a host that supplies backend `fixture-a` and recorded consent for the host route, **When** the studio
   provider command runs with backend `fixture-a`, **Then** it succeeds, the run record names provider class `host` and
   backend `fixture-a`, and a wire receipt lists the backend, the request hash, the response hash and one transport
   attempt.
2. **Given** the same host, **When** no consent is recorded, **Then** the command is refused for missing consent, the
   fixture receives 0 requests, and no command-line option skips the consent step (planted fault: a bypass option or
   direct call path must fail the test).
3. **Given** the same host, **When** the call fails at the fixture, **Then** it is not retried, resent or sent to any
   other backend, and the record says failed with the backend named.

---

### User Story 2 - No host client means a typed unavailable and a not-run arm (Priority: P1)

When the host does not supply a client for the named backend (the plain command-line host never does), the command
refuses with a typed "host backend unavailable" result, nothing is contacted, and the experiment runner records that
optional arm's cells as not-run. The default offline arm's pass or fail is computed exactly as if the optional arm did
not exist.

**Why this priority**: acceptance part 1 and 2; an optional arm must never be able to sink or rescue the default result.

**Independent Test**: the plain command-line host with backend `fixture-a` selected returns the typed unavailable result;
the arm check over a planted experiment with default offline cells and unavailable optional cells reports the optional
arm `not_run` and the same default verdict as the experiment without the optional arm.

**Acceptance Scenarios**:

1. **Given** a host without any supplied client, **When** a host backend is selected, **Then** the command exits with
   the typed code `studio.provider.host_unavailable`, contacts nothing and records nothing as sent.
2. **Given** a host that supplies `fixture-a` only, **When** `fixture-b` is selected, **Then** the same typed result is
   returned.
3. **Given** an experiment with a passing default offline arm and an optional arm whose backend is unavailable, **When**
   the arm check runs, **Then** the optional arm is `not_run`, its cells are counted as neither pass nor fail, and the
   default verdict equals the verdict computed without the optional arm.
4. **Given** an optional arm cell marked pass or fail while its backend was unavailable, **When** the arm check runs,
   **Then** it is refused (`not_run_required`).

---

### User Story 3 - Labels follow the route, never the claim (Priority: P1)

A result is labelled by its actual route: mock, replay and fixture routes are never live, whatever a backend or a record
claims. Selecting the same optional arm again gives the same route and label.

**Why this priority**: acceptance part 1 (planted fault: a mock relabelled live) and part 3.

**Independent Test**: a test host supplies a fixture backend that claims to be live; the command refuses it; a planted
experiment record with a fixture route labelled live is refused by the arm check; two selections of the same arm give
identical route and label fields.

**Acceptance Scenarios**:

1. **Given** a supplied backend whose provider is a mock or fixture but which declares itself live, **When** it is
   selected, **Then** the command refuses with `studio.provider.label_mismatch` before anything is sent.
2. **Given** an experiment cell record whose route is mock, replay or fixture and whose label is live, **When** the arm
   check runs, **Then** it is refused (`mock_relabelled_live`).
3. **Given** the same optional arm selected twice with the same host, **When** the two run records are compared, **Then**
   provider class, backend name, live flag and mock flag are identical.
4. **Given** the default test path (no host backend selected), **When** it runs twice, **Then** both runs give
   byte-identical outputs and make no outbound connection.

### Edge Cases

- A backend name is 1 to 64 characters of letters, digits, `.`, `_` and `-`; any other name is a usage error before the
  host is asked.
- A host that supplies a client which throws or returns nothing is treated as unavailable (typed), never as a crash.
- Consent is recorded per backend name (`host:<name>`), so consent for `fixture-a` does not cover `fixture-b`.
- A backend that the host marks live must still pass the host's own transport rules; the studio library adds no network
  code and does not check hosts or certificates itself.
- An optional arm with no cells, or whose every cell is not-run, still shows in the arm check as `not_run`, never as
  missing or as pass.
- Older experiment records without arm fields are read as the default arm (the old route).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio provider commands MUST accept a host route that names a backend; the backend is resolved only
  through a client the host supplies; the studio library MUST NOT gain network code.
- **FR-002**: With no client for the named backend (no host hook, an unknown name, or a client that fails or returns
  nothing), the command MUST return the typed result `studio.provider.host_unavailable` (exit 7), contact nothing and
  record nothing as sent; every other studio or MCP command that takes a provider MUST answer a host route the same way.
- **FR-003**: A host route MUST pass the same consent gate (scope `host:<name>`), budget reservation, single-call,
  no-retry, no-resend and no-switch rules as the existing mock and replay routes (missing consent: exit 8,
  `studio.consent.required`); there MUST be no option or call path
  that skips consent.
- **FR-004**: Every host-route run record MUST name provider class `host`, the backend name, the live flag and the mock
  flag, and carry a wire receipt (backend, request hash, response hash or none, transport attempts).
- **FR-005**: A supplied backend whose provider reports itself as a mock (fixture, mock or replay) but which declares
  live MUST be refused before sending (`studio.provider.label_mismatch`, exit 7).
- **FR-006**: The experiment runner MUST offer a read-only arm check over experiment cell records that: reports each
  arm's state; requires optional-arm cells with an unavailable backend to be `not_run` (`not_run_required`); refuses a
  mock, replay or fixture route labelled live (`mock_relabelled_live`); computes the default arm's verdict (`pass`, `fail`,
  `incomplete`) from all cells and from default-arm cells only and refuses a difference (`default_changed`); and refuses two cells of the same arm with differing
  route or label (`arm_route_changed`).
- **FR-007**: The default path (offline, no host route) MUST stay byte-for-byte deterministic and offline.
- **FR-008**: Records written before this feature (no arm fields) MUST be read as the default arm.
- **FR-009**: Tests MUST use in-process fixture backends supplied by a test host and planted records only, with zero
  outbound connections; a fixture result is labelled a fixture, never a real model.
- **FR-010**: The host route MUST be selected as `--provider host:<name>`; a supplied client MUST declare its worst-case
  cost per call, else it is refused before sending (`studio.provider.price_unknown`, exit 9); consent for `host:<name>` MUST be
  recordable only while the running host supplies that backend.

- **FR-011**: The host route MUST NOT read, copy or log any credential; whatever a host's client needs to authenticate
  stays inside the host, and the manifest, receipt and errors carry no credential.

### Key Entities

- **Host backend**: a named client the host supplies, with a live flag and a mock flag.
- **Wire receipt**: backend name, request hash, response hash (or none), transport attempts; no prompt or answer text.
- **Arm**: a named set of experiment cells; default or optional; for an optional arm, the backend it needs.
- **Arm check report**: per arm the state (`ran`, `not_run`), cell counts, refusals, and the default verdict.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With a supplied fixture backend and consent, 100% of runs name the backend and carry a wire receipt; the
  fixture receives exactly one request per command.
- **SC-002**: Without consent, the fixture receives 0 requests in 100% of runs (planted bypass fails the test).
- **SC-003**: Without a supplied client, 100% of selections return the typed unavailable result and 0 connections.
- **SC-004**: The default arm's verdict is identical with and without the optional arm in 100% of planted experiments.
- **SC-005**: A mock or fixture labelled live is refused in 100% of cases (command and arm check).
- **SC-006**: Two runs of the default path give byte-identical outputs.

## Assumptions

- The plain command-line hosts (`midigenesis_studio_core`, `midigenesis_ws`) supply no backend client in this feature;
  a host that supplies a live network client is a later, separately consented feature (a new id).
- Experiment cell records for the arm check are written by the experiment scripts; this feature defines their arm fields
  but does not change existing experiment scripts.
- "Fixture endpoint" means an in-process fixture backend of a test host, not a local network server.
