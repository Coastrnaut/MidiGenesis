# Feature Specification: MG-139 Provider networking policy

**Feature Branch**: `main` (spec directory `139-mg-139-provider-networking-policy`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-139 Provider networking policy: replace the loopback-only runtime rule with an opt-in explicit HTTPS provider allowlist plus loopback support; update all policy/tests/help. Acceptance: offline mode makes zero network calls; remote HTTPS policy and refusal paths tested."

## Clarifications

### Session 2026-11-30

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Where are the network mode and allowlist stored? → A: In per-user application settings (never in project files, exports or logs); absent settings mean offline with an empty allowlist.
- Q: Does entering a loopback endpoint in the studio switch networking on automatically? → A: No. The user must select the mode explicitly in the Models panel; an endpoint configured while offline is kept but not contacted, and the panel says why.
- Q: What happens to code that still asks "is this a loopback URL"? → A: It keeps working as the local-only evaluation of the same policy, so behaviour and reason codes stay consistent.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Offline by default (Priority: P1)

A user installs MidiGenesis and composes without changing any setting. The application never opens
a network connection, even if a provider endpoint was typed into a field, until the user explicitly
switches networking on.

**Why this priority**: Offline-by-default is a constitutional guarantee; every later provider feature builds on it.

**Independent Test**: With default settings, attempt a provider request toward a local listening test server; the request is refused before any connection and the server records zero connections.

**Acceptance Scenarios**:

1. **Given** default settings, **When** any provider request is attempted, **Then** it is refused with an "offline" reason and no connection is made.
2. **Given** the offline mode and a configured endpoint, **When** composition runs, **Then** the deterministic offline engine is used and the provenance records that networking was off.

---

### User Story 2 - Local model on this machine (Priority: P1)

A user running a local model server switches networking to "local only". Requests to loopback
addresses are permitted; anything that is not loopback is refused.

**Why this priority**: Preserves the existing optional local LLM path under the new policy.

**Independent Test**: In local-only mode, a loopback endpoint is accepted; a remote HTTPS host (even an allowlisted one) is refused.

**Acceptance Scenarios**:

1. **Given** local-only mode, **When** the endpoint is `http://127.0.0.1:1234/v1`, `http://localhost:1234/v1` or `http://[::1]:1234/v1`, **Then** it is accepted.
2. **Given** local-only mode, **When** the endpoint is any non-loopback host, **Then** it is refused with a reason naming the mode.

---

### User Story 3 - Explicitly approved remote provider (Priority: P1)

A user who wants to use a hosted provider switches networking to "approved remote" and adds the
provider host to an explicit allowlist (the official Anthropic API host is offered as a known entry
but stays inactive until the user adds it). Only HTTPS requests to exactly those hosts and ports are
allowed; loopback stays allowed.

**Why this priority**: Enables the round-2 Claude backend without weakening the default.

**Independent Test**: Evaluate a table of endpoints under approved-remote mode with an allowlist containing `api.anthropic.com`; only the allowlisted HTTPS host on its port and loopback pass.

**Acceptance Scenarios**:

1. **Given** approved-remote mode with `api.anthropic.com` allowlisted, **When** the endpoint is `https://api.anthropic.com/v1/messages`, **Then** it is accepted.
2. **Given** the same settings, **When** the endpoint is `http://api.anthropic.com/...` (no TLS), `https://user:pw@api.anthropic.com/...`, `https://api.anthropic.com:8443/...`, `https://api.anthropic.com.evil.example/...`, `https://evil.example/...`, `https://10.0.0.5/...`, `https://169.254.169.254/...` or `https://[fe80::1]/...`, **Then** each is refused with a specific reason.
3. **Given** approved-remote mode with an empty allowlist, **When** any remote host is requested, **Then** it is refused; the known Anthropic entry is not active by default.
4. **Given** an allowed request, **When** the server answers with a redirect, **Then** the redirect is not followed.

### Edge Cases

- Host comparison is case-insensitive and ignores a trailing dot; lookalike suffix/prefix hosts never match.
- An IP literal that is loopback is treated as loopback; any other IP literal for a remote provider is refused unless it is explicitly allowlisted as a public address (private, link-local, unique-local, unspecified and multicast are always refused in this feature).
- Malformed URLs, empty hosts, non-HTTP(S) schemes and URLs longer than 2048 characters are refused.
- Policy evaluation never contacts the network (no DNS lookups).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST provide three network modes — offline (default), local-only, approved-remote — selected only by explicit user action in the Models panel and persisted in per-user settings (never in projects, exports or logs); configuring an endpoint MUST NOT change the mode.
- **FR-002**: In offline mode every provider request MUST be refused before any connection is attempted.
- **FR-003**: In local-only mode only loopback endpoints (127.0.0.0/8, ::1, localhost) over HTTP or HTTPS MUST be accepted.
- **FR-004**: In approved-remote mode, a non-loopback endpoint MUST be accepted only when its scheme is HTTPS, it has no user-info, and its host (exact, case-insensitive) and effective port match an entry in the user's explicit allowlist.
- **FR-005**: The official Anthropic API host MUST be available as a known allowlist entry that is inactive until the user adds it.
- **FR-006**: Private (10/8, 172.16/12, 192.168/16), carrier-grade NAT (100.64/10), link-local (169.254/16, fe80::/10), unique-local (fc00::/7), unspecified and multicast IP literals MUST be refused for remote providers.
- **FR-007**: Redirects MUST NOT be followed automatically for any provider request.
- **FR-008**: Every decision MUST carry a stable reason code and a human-readable reason. Codes: `net.offline`, `net.local_only`, `net.bad_url`, `net.too_long`, `net.scheme`, `net.userinfo`, `net.not_allowlisted`, `net.port`, `net.private_address`, `net.ok_loopback`, `net.ok_allowlisted`.
- **FR-011**: The Models panel MUST let the user choose the mode, add the known Anthropic entry or a custom HTTPS host (host + port), and remove entries; changes take effect for the next request and are shown in the panel.
- **FR-012**: Missing, unreadable or invalid persisted network settings MUST be treated as offline with an empty allowlist.
- **FR-009**: The composition core MUST remain free of networking; the policy lives in the optional service layer.
- **FR-010**: Security, IP and user documentation MUST describe the three modes, the allowlist and the defaults; the previous "loopback only" statements MUST be replaced.

### Key Entities

- **Network mode**: offline | local-only | approved-remote.
- **Allowlist entry**: host, port (default 443), label, source (known/user).
- **Policy decision**: allowed flag, reason code, reason text, normalised URL.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With default settings, 0 connections are observed by a local test server across all attempted provider requests.
- **SC-002**: 100% of the endpoint table in User Story 3 (≥ 12 cases) produces the specified accept/refuse outcome with the expected reason code.
- **SC-003**: The existing local LLM tests continue to pass in local-only mode.
- **SC-004**: No document states that only loopback endpoints are permitted.

## Assumptions

- Secure credential storage (MG-169), consent dialog (MG-171) and DNS-resolution/SSRF checks (MG-170) are delivered later; this feature provides the mode/allowlist policy they build on.
- Existing callers that used the loopback validator keep working through the local-only path.
