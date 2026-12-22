# Feature Specification: Failover requests pass the same destination and consent checks (MG-2876)

**Feature Branch**: `feat/r7-g001-privacy`

**Created**: 2026-12-21

**Status**: Draft

**Input**: Ledger MG-2876, a rule-8 addition to the passed MG-482 (unified provider factory). AC-1: destination allowlist and
resolved-address check applied to the failover/alternate connection. AC-2: consent grants only written on a person's answer;
reopen/resume never re-authorizes network use. AC-3: factory audit observes chains; external caller routing and grant-site
restriction. AC-4: no-switch behaviour across four classes. AC-5: exact-payload preview byte check, raw-media refusal,
allowlist/TLS/no-redirect.

## Clarifications

### Session 2026-12-21

Autonomous run: each answer is the recommended, reversible default.

- Q: Which "alternate connection" does AC-1 mean? → A: The key-file account failover (MG-172), the only path that sends a
  second request on its own after a refusal; provider switches always need a person's choice and fresh consent (MG-493) and
  are covered by AC-4.
- Q: Which "four classes" does AC-4 mean? → A: The four failure classes that must never switch silently: rate limit, spend
  limit, overload, and authentication or permission without a key-file account.
- Q: Does this feature change product code? → A: Only a test seam: the Claude adapter accepts an optional planted name resolver
  (empty in the product, so the system lookup is used as before), like the local-model adapter already does. The per-request
  checks already run in the guarded transport.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The account failover request is judged like the first one (Priority: P1)

A musician uses a key file with several accounts. When the first account's key is rejected, the studio retries once with the
next account (MG-172). That second request must go to an approved destination and pass the same name-resolution check as the
first: if the name now resolves to a private address, nothing is sent.

**Why this priority**: the failover is a second connection; a check applied only to the first would let a rebinding name reach
another computer.

**Independent Test**: a mock server on this computer rejects account A; the failover to account B runs; the name lookup is asked
again for B's request; when the lookup of B's request answers a private address, B's request is refused and the server sees only
A's request.

**Acceptance Scenarios**:

1. **Given** account A rejected and the name resolving to this computer both times, **When** the request runs, **Then** the
   server sees A then B, and the name was checked twice (once per request).
2. **Given** account A rejected and the name resolving to a private address on the second lookup, **When** the request runs,
   **Then** B's request is refused with the resolved-address refusal and the server sees only A's request.
3. **Given** a destination outside the approved list, **When** the request runs, **Then** no request reaches the server and no
   account is switched.

### User Story 2 - The rest of the addition is proved by named existing tests (Priority: P2)

A reviewer can see, for each remaining acceptance item, which existing test proves it.

**Independent Test**: the proof table in this spec names a test for AC-2..AC-5 and each named test passes.

**Acceptance Scenarios**:

1. **Given** the proof table, **When** its tests run, **Then** they all pass.

### Proof table (AC-2..AC-5)

| AC | What | Existing test |
|----|------|---------------|
| AC-2 | grants only on a person's answer; resume never re-authorizes | `test_consent_gate`; `governance.architecture` (consent-grant-user-sites-only) |
| AC-3 | every entry point through the one factory; adapters only in the factory | `test_provider_entrypoints`; `governance.architecture` (provider-adapter-factory-only) |
| AC-4 | no switch of account or provider for rate limit, spend limit, overload, and authentication without a key-file account | `core.failover_policy_standalone`; `test_key_file` |
| AC-5 | preview bytes equal sent bytes; raw media never sent; allowlist, https and no redirect | `test_payload_inspector`; `core.privacy_summary`; `test_redirect_allowlist`; `test_endpoint_policy` |

### Edge Cases

- The name lookup fails on the failover request: refused, nothing sent (existing MG-170 rule, now asserted for failover).
- Every account rejected: the request fails; at most one request per account; no other provider is tried.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A key-file account failover request MUST pass the destination policy and the resolved-address check again before it
  is sent.
- **FR-002**: When the failover request's check refuses, nothing MUST be sent for it and the refusal code MUST be returned.
- **FR-003**: A destination outside the approved list MUST stop the first request before any connection, so no failover follows.
- **FR-004**: The proof table MUST name an existing, passing test for each of AC-2..AC-5.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Scenario 1: 2 requests seen, 2 name checks. Scenario 2: 1 request seen, refusal code returned. Scenario 3: 0 requests.
- **SC-002**: Every test in the proof table passes (100%).
- **SC-003**: Planted fault: when the second lookup answers this computer instead of a private address, scenario 2's check of
  "only A's request seen" fails (the new test detects a failover that skips the re-check).

## Assumptions

- Only fake keys and mock servers on this computer; no real model, key or outside connection; the planted resolver means no real
  name lookup is made.
- The failover rule itself (which failures switch accounts) is MG-172/MG-493 and is unchanged.
