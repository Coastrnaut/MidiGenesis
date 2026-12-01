# Feature Specification: MG-566 Provider consent and privacy race

**Feature Branch**: `566-mg-566-provider-consent-and-privacy-race`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-566 Provider consent and privacy race: Revoke during queued/running request, switch branch and restart. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: No new unauthorized requests; completed results retained; privacy checks enforced."

Phase: Usability and fault-injection testing. Builds on MG-171 (network consent and revocation), MG-179 (privacy and
redaction), MG-482 (unified provider factory), MG-486 (consent policy), MG-487 (payload preview binding), MG-339/341
(request journal), MG-346 (startup recovery) and MG-382 (branch switch). A race verification with the real adapter and
transport against a scripted local server; any defect found is repaired test-first.

## Clarifications

### Session 2026-12-01

Answered autonomously with documented, reversible defaults (no owner blocker).

- Q: What stands in for the provider's transport so that transmissions can be counted? → A: The real OpenAI-compatible adapter and the real guarded transport, built by the provider factory with the consent gate, talking to a scripted loopback HTTP server (protocol only) that counts and keeps every request; plus the process-wide transport attempt counters.
- Q: How is "revoke while running" made deterministic? → A: The server holds the second request without answering; a timer on the same thread fires the withdrawal the moment the server has received it, while the transport waits.
- Q: What does "queued" mean here? → A: Requests whose intent is recorded in the request journal after the withdrawal; each dispatch goes through the provider chain, which refuses before transmission.
- Q: What does "completed results retained" mean? → A: The proposal stored as the request journal receipt of the completed request stays available after withdrawal, after a branch switch and after reopening the song.
- Q: Which privacy checks are enforced? → A: The transmitted body equals the chain's payload preview byte for byte; a fake key-like secret, a Windows file path and an e-mail address typed into the prompt are redacted (counted in the preview's redaction report); only two messages (system and user) travel.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Withdrawing consent stops everything new at once (Priority: P1)

The musician has allowed a model provider; one request has finished, one is in progress and two are waiting. The
musician withdraws consent. The request in progress is cancelled, the waiting ones never leave the computer, and the
finished result stays saved in the song.

**Why this priority**: Sending data after consent was withdrawn is the gravest privacy failure.

**Independent Test**: A scripted local server counts every request it receives; the process-wide transport counters
count every transmission attempt; withdrawal happens exactly while the server holds the running request.

**Acceptance Scenarios**:

1. **Given** a request in progress, **When** consent is withdrawn, **Then** it ends as cancelled (or refused) and no
   further request reaches the server.
2. **Given** queued requests, **When** consent has been withdrawn, **Then** each is refused before any transmission.
3. **Given** a result completed before the withdrawal, **Then** it remains stored and available.

### User Story 2 - Switching branch and restarting do not bring requests back (Priority: P1)

After the withdrawal the musician switches to an alternative, closes the song and opens it again. Nothing is sent on the
switch or on reopen; the persistent permission is gone; a new request is refused until the musician grants consent
again; the stored result is still there.

### User Story 3 - Only the minimized, redacted request leaves the computer (Priority: P2)

Whatever reaches the provider is exactly what the payload preview showed, contains only the request's own fields, and
has key-like secrets, file paths and e-mail addresses typed into the prompt replaced before transmission.

### Edge Cases

- Withdrawal between two queued requests (the next one is refused).
- Reopen with a session-only grant (gone after restart) versus a persistent grant that was withdrawn (also gone).
- A new grant after withdrawal: only a new provider instance may send, exactly one request each time.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: After withdrawal, the number of requests reaching the provider endpoint and the number of transport
  attempts MUST NOT increase until a new explicit grant.
- **FR-002**: A request in progress at withdrawal MUST end without a result (cancelled or refused).
- **FR-003**: Queued requests MUST be refused before transmission with a consent reason.
- **FR-004**: Results completed and stored before withdrawal MUST remain stored and available, also after restart.
- **FR-005**: Switching branch and reopening the song MUST send nothing; the withdrawn persistent grant MUST stay
  withdrawn after restart.
- **FR-006**: The transmitted body MUST equal the payload preview byte for byte, contain only the request fields, and
  contain no key-like secret, file path or e-mail address from the prompt.
- **FR-007**: No real provider is contacted; the endpoint is a scripted local server and is labelled as such.

### Key Entities

- **Consent grant**: destination, model, scope (session, persistent); withdrawal.
- **Request state**: completed, running, queued, refused.
- **Transmission count**: requests received by the endpoint; transport attempts.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 requests and 0 transport attempts after withdrawal until a new grant.
- **SC-002**: 100% of completed results present after withdrawal and after restart.
- **SC-003**: 100% of transmitted bodies equal their previews with 0 secrets, paths or e-mail addresses.

## Assumptions

- The local OpenAI-compatible adapter under the "require consent for local servers" policy stands in for any provider
  that needs consent; the same gate wraps the Claude adapter.
- Deterministic interleavings on one thread (the withdrawal fires while the transport waits for the held response); no
  claim about arbitrary thread schedules.
- No studio window is opened.

## Non-goals

- Real Claude or LM Studio calls; provider-side retention (MG-484); new consent user interface.
