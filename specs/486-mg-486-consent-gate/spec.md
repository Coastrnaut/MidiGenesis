# Feature Specification: MG-486 Consent gate

**Feature Branch**: `486-mg-486-consent-gate`

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-486 Consent gate: Enforce existing destination/model consent on all provider paths including status checks (connection tests, provider studio checks, model listing) and local actions as configured. Acceptance: denied or revoked consent yields zero requests; no automatic re-authorization on resume. Reconcile with MG-171's loopback rule: loopback local endpoints are exempt by default, but this must become an explicit, persisted, tested policy setting (exempt vs require consent for loopback) rather than an implicit exception, applied identically by the factory, adapters and model listing."

**Dependency and divergence**: The nominal predecessor is MG-485 (provider budget ledger). MG-485 needs durable workspace persistence (MG-317+), which is still being built, so the lead moved MG-486..MG-489 ahead of it (autocreator.md section 7 allows provider-pipeline work to move forward). This feature does not depend on anything MG-485 adds. It builds on MG-482 (factory), MG-483 (profile IDs) and MG-484 (role routing), which are on main. The divergence is recorded here and in the plan.

## Clarifications

### Session 2026-11-30

Resolved autonomously as documented, reversible defaults (round 3 agent rule). None of them is an owner approval; no owner blocker was found.

- Q: Does using a persistent ("remember") grant after a restart count as automatic re-authorization? → A: No. A persistent grant is the musician's own standing answer for that exact destination and model and is honoured until revoked. What resume must never do is create, widen or restore a grant: session grants vanish on restart, and a revoked gate stays revoked.
- Q: Is the loopback policy per profile or global? → A: One global per-user setting stored with the provider settings (default "exempt"). Per-profile policy can come with the profile editor later (MG-483 follow-ups); a global "require" is the conservative superset.
- Q: Which value does a damaged or unknown stored policy load as? → A: "require" (fail closed); only the literal "exempt" or a missing key (the MG-171 default) loads as exempt.
- Q: Does the studio prompt for loopback consent, or only refuse? → A: The compose and composer-session paths prompt with the existing consent dialog (FR-009). Status checks and model listing refuse without prompting when no grant exists, and say why; this keeps checks side-effect free.
- Q: How is "zero requests" demonstrated? → A: Loopback fake servers count accepted connections and requests; tests assert the count is 0 for every refused path, and an architecture rule limits where grants can be written.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Nothing is contacted without consent, on every path (Priority: P1)

A musician has selected Claude (or an approved remote compatible server) but has not allowed network use for that destination and model, or has declined the consent dialog. Whether they compose, run a composer session, press "check" in the provider studio, test the connection in the Models panel or ask for the server's model list, nothing is sent.

**Why this priority**: Consent is the core privacy promise (MG-171) and the Round 3 rules require zero unauthorized requests. Status checks and model listing are easy to forget because they look harmless, but they still contact the destination.

**Independent Test**: For every entry point the factory knows, and for model listing, run with a loopback fake server and a consent source that says "no". The fake server receives zero connections, and each path reports a consent failure.

**Acceptance Scenarios**:

1. **Given** a remote provider without a grant, **When** any entry point (compose, composer session, studio check, connection test, smoke and hybrid tools) builds and uses its chain, **Then** the result is `consent_required` and the destination receives 0 requests.
2. **Given** a remote compatible endpoint without a grant, **When** the model list is requested, **Then** it is refused with `consent.required` and 0 requests are made.
3. **Given** a chain built with neither a consent store nor an embedded consent check for a destination that requires consent, **When** it is built, **Then** the factory refuses (`factory.consent_missing`) and nothing is constructed or sent.

---

### User Story 2 - Revocation is final for running work, and resume never re-authorizes (Priority: P1)

The musician revokes consent while work is queued or running, or closes the app with a "this session" grant and reopens the project later. Revoked or expired consent stays revoked: queued requests never start, the running request is cancelled, and reopening a project or resuming a task never grants consent again on the musician's behalf. Only the musician's own answer in the consent dialog grants consent.

**Why this priority**: The AutoCreator acceptance is "denied or revoked consent yields zero requests; no auto reauthorization on resume".

**Independent Test**: Grant, send one request, revoke, then attempt more sends (including after re-granting on the same chain) and confirm the request count stays at 1. Simulate a restart by creating a new consent store on the same settings: a session grant is gone and the chain refuses. An architecture rule confirms consent is granted only at the user-prompt sites.

**Acceptance Scenarios**:

1. **Given** a chain with a consent gate and a grant, **When** consent is revoked, **Then** every later send on that chain is refused with `consent.revoked` and 0 further requests reach the destination, even if consent is granted again (a new chain is needed).
2. **Given** a session-scoped grant, **When** the application restarts (new consent store on the same settings file), **Then** no grant exists and sends are refused with 0 requests.
3. **Given** a persistent grant that was revoked, **When** the store is reopened, **Then** the grant is still absent.
4. **Given** the source tree, **When** the architecture check runs, **Then** consent grants are written only by the consent dialog flow and the user-prompt sites, never by provider, orchestration or resume code.

---

### User Story 3 - Loopback exemption is an explicit, tested setting (Priority: P2)

By default a local server on this computer (loopback, for example LM Studio at 127.0.0.1) needs no consent, as MG-171 decided: the data never leaves the computer. A musician who wants to be asked anyway, for example because their local server forwards requests elsewhere, switches the setting "Ask before contacting servers on this computer" on. From then on, loopback endpoints are treated exactly like remote ones on every path: composing, sessions, status checks and model listing.

**Why this priority**: The exemption already exists, but implicitly. Making it a named, persisted policy closes the "local endpoints may forward data externally" gap from autocreator.md section 5 without changing the default behaviour.

**Independent Test**: With the policy set to "require", a loopback fake server receives 0 requests from the chain and from model listing until a grant exists; with the default "exempt", it is contacted as before. The setting survives save and load.

**Acceptance Scenarios**:

1. **Given** the default policy (exempt), **When** a loopback chain is built without a consent source, **Then** it builds and works as before (MG-171 preserved).
2. **Given** the policy "require", **When** a loopback chain is built without a consent source, **Then** the factory refuses with `factory.consent_missing`; with an embedded check that says "no", the send is refused with `consent.required` and the loopback server receives 0 requests.
3. **Given** the policy "require" and no grant, **When** the model list is requested from a loopback server, **Then** it is refused and 0 requests are made.
4. **Given** the policy saved as "require", **When** settings are loaded, **Then** the policy is "require"; an unknown stored value loads as the safer "require".

### Edge Cases

- The capability flags reported to callers (`requiresConsent`) must agree with the policy, so callers that prompt for consent (composer session) also prompt for loopback when required.
- Revoking one destination must not affect gates for other destinations.
- An unknown stored policy value is never treated as "exempt".
- Offline and mock providers never need consent (nothing leaves the process).
- A consent check that throws is not possible (checks are plain functions); a missing check is treated as "no".

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST have one named consent policy with a loopback setting of exactly two values, "exempt" (default, MG-171) and "require", and one rule that decides whether a provider needs consent from its kind, whether it is remote, and the policy.
- **FR-002**: The factory, both adapters, model listing and the capability flags MUST all use that single rule. No path may have its own exception.
- **FR-003**: The factory MUST refuse to build a chain that needs consent under the policy unless a consent gate or embedded consent check is supplied; nothing is constructed that could send.
- **FR-004**: Every send and every model-list call that needs consent MUST check the grant immediately before the request. Without a grant: zero requests, failure kind `consent_required`.
- **FR-005**: Status checks (studio check, connection test) and model listing MUST follow the same rule as composing; there is no status-check exemption.
- **FR-006**: Revocation MUST make the affected gate refuse permanently (`consent.revoked`), cancel the request in flight and fail every queued request; a new grant does not reopen a revoked gate.
- **FR-007**: Session grants MUST NOT survive a restart; reopening a project or resuming a task MUST NOT grant consent. Only user-prompt sites may write grants (architecture rule).
- **FR-008**: The loopback policy MUST be persisted with the provider settings and editable in the Models panel; an unknown stored value loads as "require".
- **FR-009**: Studio entry points that compose with a loopback endpoint under "require" MUST ask for consent first (the same dialog as for remote endpoints), and send nothing when declined.

### Non-Functional Requirements

- **NFR-001**: The policy rule is Qt-free and network-free (core).
- **NFR-002**: No existing behaviour changes under the default policy; existing tests stay green.
- **NFR-003**: Consent records still hold no secrets or prompt text.

### Key Entities

- **Consent policy**: the loopback setting (exempt or require). Owned by the user's provider settings; contains no secrets.
- **Consent grant**: provider, destination and model identity, scope session or persistent (MG-171, unchanged).
- **Consent decision**: the outcome of the rule for a given provider (required or not), recomputed on every check.

### Non-goals

- Budget reservation and its durable ledger (MG-485).
- Payload preview binding (MG-487) and context minimization (MG-488).
- Durable per-workspace consent records (the workspace service, MG-317+, does not exist yet; grants stay in per-user settings).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Across every entry point and model listing, 0 requests reach a destination that needs consent while no grant exists (tested with loopback fakes counting connections).
- **SC-002**: After revocation, 0 further requests are made by the revoked chain, including after a re-grant.
- **SC-003**: After a simulated restart, 0 session grants remain and 0 requests are sent without a new user grant.
- **SC-004**: With the default policy, 100% of the existing loopback behaviour is unchanged (existing tests pass).
- **SC-005**: The loopback policy round-trips through settings with 100% fidelity and unknown values load as "require".

## Assumptions

- "Local actions as configured" means local (loopback) provider requests, governed by the loopback policy; local offline algorithms never contact anything and never need consent.
- The per-user settings file stays the home of grants and the policy until the workspace service exists.
- The existing consent dialog is reused for loopback prompts; its text already names the destination.
