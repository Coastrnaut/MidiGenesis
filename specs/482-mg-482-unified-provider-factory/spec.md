# Feature Specification: MG-482 Unified provider factory

**Feature Branch**: `482-mg-482-unified-provider-factory`

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-482 Unified provider factory: Route every studio, orchestration and approved MCP outbound path through shared guarded provider pipeline. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: No direct adapter bypass; architecture test and mocks. Preserve existing functionality and approved Round 3 decisions."

**Dependency and divergence**: The ledger names MG-481 as the conservative sequencing predecessor. MG-481 is still pending. This feature is moved forward as a P0 prerequisite under autocreator.md section 7 ("Lead may move prerequisite provider pipeline work forward before orchestration/GUI; document dependency and merge before declaring end-to-end gates"). It touches no agent-visualization code (MG-467..MG-481), so nothing there depends on it. End-to-end orchestration gates that use this pipeline must not be declared until the lead has merged it.

## Clarifications

### Session 2026-11-30

These answers were resolved autonomously as documented, reversible defaults (owner rule: "work autonomously"). None of them is an owner approval.

- Q: Should the composer-session path also get key-file account failover now that all paths share one factory? → A: No. Keep each entry point's existing layer set where a layer changes what the user sees (failover). The factory makes failover available when an account pool is passed. Unifying it is deferred to an owner-visible decision.
- Q: Where are budget and audit state kept for a chain? → A: In memory, per chain (as today). Durable budget and attempt persistence is MG-485, and durable audit belongs to the workspace features. Nothing is written to disk by the factory.
- Q: Which files may still construct adapters directly? → A: Only the factory implementation (src/qt/provider_factory.cpp) and the adapters' own implementation files (src/qt/claude.cpp, src/qt/llm.cpp). Adapter contract tests in tests/qt and tests/gui are exempt. The scan covers src/ and tests/tools/.
- Q: How do chains built on a worker thread satisfy consent without touching the GUI-owned consent store? → A: They pass an embedded consent check in the adapter configuration, as the compose jobs do today. The factory accepts either that or a gate (store and request), and refuses to build when neither is present.
- Q: Does MCP need migration? → A: No outbound MCP path exists (midigenesis_mcp links only the Qt-free core, which the existing ADR 0005 link rules enforce). The new rule's network-object scan also covers src/mcp. Nothing needs migrating.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every model request takes the same protected path (Priority: P1)

A musician who enables Claude or a local Qwen server and then uses any studio feature that asks a model (Compose with a model plan, the composer session, the provider studio's status check, the Models panel connection test) gets the same protections every time. These are the network policy, consent for the exact destination and model, privacy redaction, the session budget, an audit record, and request/response validation. Today every feature assembles its own chain of protections, so some get fewer layers than others. After this feature, the protections no longer depend on which button was pressed.

**Why this priority**: This is the safety contract the whole Round 3 provider routing phase builds on (MG-483..MG-496). A single path that skips a protection would make every later guarantee untrue.

**Independent Test**: Replace the real adapters with recording mocks through the factory's test seam. Trigger each studio entry point and check that each one asked the factory for a chain, under its own entry-point label, with the required layers present in the required order.

**Acceptance Scenarios**:

1. **Given** the studio with a mock adapter builder installed, **When** the user runs Compose with Claude, Compose with the local server, a composer session with provider use, the provider studio status check or the Models connection test, **Then** each request reaches the adapter only through a factory-built chain, and the chain is recorded with that entry point.
2. **Given** a factory-built chain, **When** a request is sent, **Then** it passes, in order: validation, audit recording, privacy redaction, budget check, consent check, account failover (Claude with key-file accounts only), and finally the adapter, whose transport applies the network/endpoint policy.
3. **Given** offline mode (the default), **When** any entry point is used, **Then** nothing is constructed that could open a connection, and the user sees the existing "unavailable"/"offline" message.

---

### User Story 2 - The build refuses a new bypass (Priority: P1)

A maintainer who later adds code that constructs a Claude or OpenAI-compatible adapter directly, or creates a network object outside the guarded transport, gets a failing architecture test. The test names the file and line.

**Why this priority**: Without an automated guard, the single-path guarantee erodes as soon as the next feature is added.

**Independent Test**: Run the architecture checker on a temporary tree that contains a planted direct construction. It must fail with the file and line. The real tree must pass.

**Acceptance Scenarios**:

1. **Given** a source file outside the factory that declares, `new`s or `make_shared`s a `ClaudeMessagesProvider` or `OpenAiCompatibleProvider`, **When** the architecture check runs, **Then** it fails and names the rule, file and line.
2. **Given** a source file outside the guarded transport that creates a Qt network object (access manager, request, socket), **When** the check runs, **Then** it fails.
3. **Given** the current tree after migration, **When** the check runs, **Then** it passes.

---

### User Story 3 - Account failover stays narrow (Priority: P2)

A musician with several key-file accounts sees an automatic account switch only when a key is unusable (HTTP 401/403). Rate limits (429), spend limits and overload (529) are never answered by switching accounts. This applies on every Claude path that uses key-file accounts.

**Why this priority**: The owner explicitly approved failover only for unusable keys. The factory must not widen it.

**Independent Test**: Use a scripted adapter that returns 401, 403, 429, a spend-limit refusal and 529 through a factory chain with a two-account pool, and check when the active account changes.

**Acceptance Scenarios**:

1. **Given** two key-file accounts, **When** the first returns 401 or 403, **Then** the chain switches once to the second account and records a notice.
2. **Given** two key-file accounts, **When** the first returns 429, a spend limit or 529, **Then** no switch happens and the failure is returned unchanged.

---

### User Story 4 - Consent behaviour is unchanged and documented (Priority: P2)

A musician using a local LM Studio/Qwen server on this computer (loopback) is not asked for network consent, as before (MG-171: loopback needs none). Remote destinations (Claude, approved compatible HTTPS hosts) are never contacted without a session or persistent grant for that exact destination and model.

**Independent Test**: Build chains for a loopback endpoint and for a remote endpoint without a grant. The loopback chain sends with no consent prompt. The remote chain refuses with consent_required and nothing reaches the adapter.

**Acceptance Scenarios**:

1. **Given** a loopback local endpoint, **When** a chain is built and a request is sent, **Then** no consent is requested and the request reaches the adapter.
2. **Given** a remote adapter and no consent source (neither a consent store and request nor an embedded consent check), **When** a chain is requested, **Then** the factory refuses to build it with an actionable error. No chain is returned and nothing is sent.
3. **Given** a remote adapter with a consent store but no grant, **When** a request is sent, **Then** it fails with consent_required and the adapter is never called.

### Edge Cases

- A chain is requested with both or neither of the Claude and local configurations: build fails with `factory.adapter_config`.
- An account pool is passed with a local configuration: build fails with `factory.accounts_local` (key-file accounts are Claude-only). A consent store without a request, or a request without a store, fails with `factory.consent_incomplete`.
- A response with malformed tool calls is turned into a `provider.malformed` failure by the validation layer.
- A request is invalid for the adapter's capabilities (e.g. tools on a model that does not support them): it fails validation before audit, budget or consent count it as sent.
- The budget is used up: the request fails with limit_exceeded, and nothing reaches the consent gate or the adapter.
- Consent is revoked while a request is in flight: the existing gate cancels the adapter, and the chain reports a cancellation caused by revocation.
- Chains built on a worker thread (compose jobs) must not register listeners on the GUI-owned consent store. They carry an embedded consent check instead, as today.
- The audit holds at most 1000 records (`kMaxAuditRecords`). Overflow is counted, never silently dropped.
- MCP: the stdio MCP server makes no outbound connection today (it links only the Qt-free core). This feature verifies that with the same architecture rule and adds no outbound MCP path.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST provide one shared provider factory in the Qt service layer. It is the only production code allowed to construct the Claude Messages and OpenAI-compatible adapters.
- **FR-002**: Every chain the factory builds MUST compose, outermost first: request/response validation, audit recording (MG-180), privacy filtering (MG-179), budget (MG-176), consent gating (MG-171) when a consent store is supplied, account failover (Claude with an account pool only), an optional caller-supplied inner guard, then the adapter. Endpoint/network policy (MG-139/MG-170) is enforced inside the adapter's single guarded transport.
- **FR-003**: The factory MUST refuse to build a chain for an adapter that requires consent unless a consent source is present. A consent source is either a consent store with a consent request, or a non-empty consent check embedded in the adapter configuration. The refusal is `factory.consent_missing`. No chain is returned and nothing is sent: the adapter may have been built to read its capabilities, but construction does no I/O and is discarded.
- **FR-004**: Loopback local endpoints MUST keep the MG-171 behaviour: no consent is required.
- **FR-005**: Account failover MUST switch accounts only on HTTP 401/403 and never on 429, spend-limit or 529 responses. It is present only when the caller supplies an account pool.
- **FR-006**: When the caller supplies no budget limits, the chain MUST use an unlimited, ledger-only budget with zero automatic rate-limit retries. This keeps the existing request count of entry points that had no budget layer.
- **FR-007**: When the caller supplies no audit, the chain MUST keep its own hash-only audit (no transcript). The caller can read it.
- **FR-008**: The studio entry points MUST obtain their providers only from one window-owned factory instance: Compose with Claude, Compose with the local server, the composer-session provider supplier (MG-221, which also feeds the orchestration coordinator), the provider studio status check (MG-292) and the Models panel connection test. The developer smoke and hybrid-run tools MUST also use the factory.
- **FR-009**: The factory MUST offer a test seam that replaces the real adapter construction with a caller-supplied builder, and an observer that receives one record per built chain (entry point, adapter kind, layer names). Tests use these to prove each entry point goes through the factory.
- **FR-010**: An architecture check MUST fail when production code outside the factory and adapter implementation files constructs either adapter. It MUST also fail when any file other than the guarded transport creates Qt network objects. It reports rule, file and line, and is registered in CTest with a negative test.
- **FR-011**: User-visible behaviour of the migrated entry points MUST stay the same. That covers messages, offline gating, consent prompting, provenance labels and request counts. The only exception is that requests are now redacted and capped by the privacy policy on paths that previously skipped it.
- **FR-012**: The factory MUST NOT perform I/O or open connections while building a chain. Construction alone never contacts a provider.

### Key Entities

- **Provider chain request (options)**: entry point label, exactly one adapter configuration (Claude or local), optional consent store and request, privacy policy, budget limits/prices/approver, account pool and notice sink, optional audit, optional inner guard.
- **Provider chain**: an owning model provider that exposes the outermost layer plus the adapter identity, layer names, budget ledger and audit.
- **Chain record**: what the observer sees: entry point, adapter kind, layer names. It contains no secrets and no prompt text.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the studio entry points that can contact a model (5 listed in FR-008) are shown by mock tests to obtain their provider from the factory.
- **SC-002**: The architecture check reports 0 violations on the migrated tree and detects 100% of the planted bypass forms in its negative tests (declaration, `new`, `make_shared`/`make_unique`, temporary construction, network object).
- **SC-003**: 0 requests reach an adapter in the negative scenarios (offline, missing consent, revoked consent, invalid request, budget exhausted).
- **SC-004**: All existing provider, consent, budget, privacy, audit, key-file, composer session, provider studio and studio regression suites still pass unchanged.

## Assumptions

- "Network objects" means Qt Network classes that can open a connection (QNetworkAccessManager, QNetworkRequest, QTcpSocket, QSslSocket, QUdpSocket). Only the guarded transport (src/qt/llm.cpp) creates them.
- Adapter contract tests under tests/qt and tests/gui may construct adapters directly against loopback fake servers, because their purpose is to test the adapter. The developer tools under tests/tools are outbound executables and are covered by the rule.
- Persisting budget and audit across restarts belongs to MG-485/MG-486+. This feature keeps them in memory per chain, as today.
- Whether the composer-session path should also use key-file account failover is left unchanged (it has none today). Unifying that is a separate, owner-visible decision.
- Out of scope by design: this feature mutates no score, takes no lock and persists nothing, so lock, revision and durability invariants are unaffected. It adds no UI control, so there is no keyboard or accessibility impact. Existing messages and controls are unchanged.
- No real provider is contacted by any test. Mocks and the loopback fake HTTP server never count as real model results.
