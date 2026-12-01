# Feature Specification: MG-487 Payload inspector

**Feature Branch**: `487-mg-487-payload-inspector`

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-487 Payload inspector: Preview the actual minimized wire payload after redaction, the destination and sharing toggles before a provider request. Bind the exact payload hash so what is sent equals what was previewed; no secrets visible. Acceptance: exact payload binding checked after redaction; no secrets visible."

**Dependency and divergence**: The nominal predecessor is MG-486 (consent gate, done in this branch). Like MG-486, this feature was moved ahead of MG-485 (the budget ledger, which waits for workspace persistence). It builds on MG-179 (the payload preview builders, redaction and retention disclosure) and MG-482 (the factory).

## Clarifications

### Session 2026-11-30

Resolved autonomously as documented, reversible defaults (round 3 agent rule); no owner blocker.

- Q: Does the approval bind the headers too? → A: No. It binds the body bytes and the destination URL. Headers carry the credential, which the preview never reads, and account failover may switch keys. The non-secret headers are fixed by the adapter.
- Q: How long is an approval valid? → A: For exactly one transmission and only in the process that made it. It is not persisted. A retry or a second request needs a new preview and approval.
- Q: Is the inspector shown for every request by default? → A: No. It is opt-in ("Show the payload before sending", off by default) in the provider studio, so existing flows do not gain a modal. A chain without an approval object is unchanged.
- Q: What counts as "no secrets visible"? → A: The API key, any bearer token, every registered session secret and key-like strings never appear in the preview headers, the body, the rendered inspector text or failure messages. Credentials are shown as `[REDACTED]`.
- Q: Which digest is shown? → A: The lowercase hex SHA-256 of the body bytes (full value in the data, first 16 characters in the UI).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See exactly what will leave the computer (Priority: P1)

Before a provider request, the musician opens the payload inspector. It shows where the request goes (this computer or a named remote host), the provider and model, whether the network policy allows it, what the provider keeps (retention disclosure), the request headers with credentials masked, the request body exactly as it will be transmitted after redaction, how many items were redacted, and a short fingerprint of the body.

**Why this priority**: Musicians cannot judge what they share unless they see the actual minimized payload, not a description of it (Round 3 rules: "actual payload preview").

**Independent Test**: Build the preview for a request through the same chain that will send it, then send. The preview body equals the received body byte for byte, and the preview text contains no API key, token or registered secret.

**Acceptance Scenarios**:

1. **Given** a Claude or local chain and a request whose text contains a file path, an e-mail address and a key-like string, **When** the preview is built, **Then** the body shows the redaction placeholders, the headers show the credential as masked, and no secret appears anywhere in the preview or its rendered text.
2. **Given** a streaming Claude configuration, **When** the preview is built, **Then** it shows the streaming body, which is the body that is sent.

---

### User Story 2 - What is sent is what was approved (Priority: P1)

The musician approves the previewed payload. The approval is bound to the exact bytes (and destination) of that preview. If anything changed between preview and send (a sharing toggle, the prompt, the model, the destination), the request is refused and nothing is sent. Each approval covers one request.

**Why this priority**: A preview is only trustworthy if the sent request cannot differ from it (acceptance: "exact payload binding checked after redaction").

**Independent Test**: Approve a preview, then send the same request: it arrives byte-identical. Approve, then send a different request: refused with zero connections. Send twice after one approval: the second is refused.

**Acceptance Scenarios**:

1. **Given** an approved preview, **When** the same request is sent, **Then** exactly one request reaches the destination and its body digest equals the preview's.
2. **Given** an approved preview, **When** a changed request (other text, other sharing setting) is sent, **Then** it is refused with `payload.mismatch` and nothing is sent.
3. **Given** a chain that requires approval and no approval, **When** a request is sent, **Then** it is refused with `payload.not_approved` and nothing is sent.
4. **Given** a preview the network policy refuses, **When** the musician tries to approve it, **Then** approval is refused.

---

### User Story 3 - Change what is shared before sending (Priority: P2)

In the inspector the musician toggles sharing (song title, track names). The preview re-renders immediately, and only the newly shown payload can be approved.

**Why this priority**: Sharing toggles exist (MG-179/MG-292), but their effect is only credible when the musician sees it on the actual payload.

**Independent Test**: Toggle "share title" in the inspector. The preview body changes (the title appears or disappears), and approving and sending works only for the shown version.

**Acceptance Scenarios**:

1. **Given** the inspector in the provider studio, **When** the musician turns "share title" off, **Then** the body no longer contains the title, and the approval binds to that body.
2. **Given** the inspector, **When** the musician cancels, **Then** nothing is sent and no approval remains armed.

### Edge Cases

- Retries by the budget layer (off by default) would reuse a consumed approval. A retry is refused rather than sent unapproved.
- Account failover (key-file accounts) changes only the credential header, not the body. The binding covers the body and the destination URL, so failover to another key is still allowed.
- An empty or offline destination produces a preview with the policy refusal shown and cannot be approved.
- The preview never reads the credential. The token header is shown as present-and-masked, or absent.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The preview MUST be produced by the same code and configuration that send the request (same redaction policy, same body builder, same streaming and model settings) and MUST include destination, whether it leaves the computer, provider, model, policy decision, retention disclosure, headers (credentials masked), body, redaction report and a body digest.
- **FR-002**: An approval MUST bind the digest of the exact body bytes and the destination URL, MUST be single-use, and MUST be checked by the adapter immediately before transmission.
- **FR-003**: A mismatch or a missing approval (when approval is required) MUST refuse with zero requests and a typed failure (`payload.mismatch`, `payload.not_approved`).
- **FR-004**: Approval MUST be refused for a preview the network policy refuses.
- **FR-005**: No API key, bearer token or registered session secret may appear in the preview, its rendered text or any failure message.
- **FR-006**: The inspector MUST offer the sharing toggles (title, track names) and MUST re-render the preview when they change. Cancel sends nothing.
- **FR-007**: The provider studio MUST offer "Show the payload before sending" (persisted, off by default). When it is on, the check request goes through the inspector and the approval binding.
- **FR-008**: The inspector MUST be keyboard operable, and its controls MUST have accessible names.

### Non-Functional Requirements

- **NFR-001**: Building a preview performs no I/O, reads no credential and opens no connection.
- **NFR-002**: Without an approval object the chain behaves exactly as before (existing tests unchanged).

### Key Entities

- **Payload preview**: destination, URL, leaves-computer flag, provider, model, policy decision, headers (masked), body, digest, redaction report, retention disclosure.
- **Payload approval**: armed digest and URL, consumed on first use.

### Non-goals

- Context selection and wider-context opt-in (MG-488) beyond the existing title and track-name toggles.
- Response validation (MG-489).
- Previews for MCP host traffic (the external host's own terms apply).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100% of tested sends after an approval, the received body is byte-identical to the previewed body.
- **SC-002**: 0 requests reach the destination for any mismatched, unapproved or reused approval.
- **SC-003**: 0 occurrences of the API key, token or registered secrets in previews, rendered inspector text and failure messages across the test set.
- **SC-004**: A sharing toggle change is reflected in the preview in the same interaction (no extra step).

## Assumptions

- The digest is SHA-256 over the exact body bytes (S436); it detects change within one process and is not used as authentication.
- The inspector is opt-in for the provider studio check now; composing paths adopt it with the composer workspace (MG-447+).
