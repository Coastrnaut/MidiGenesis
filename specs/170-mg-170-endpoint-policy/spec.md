# Feature Specification: MG-170 Endpoint policy

**Feature Branch**: `main` (spec directory `170-mg-170-endpoint-policy`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-170 Endpoint policy: Allow explicit HTTPS Anthropic endpoint and user-approved compatible HTTPS host, loopback HTTP only; disable unsafe redirects and TLS bypass. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Reject scheme/host/userinfo/redirect/private-network surprises unless specifically approved local profile. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals. No real host is approved by this feature; which providers and local
profiles to enable remains the owner's decision.

- Q: Does a host-name resolution count as network use before consent? → A: Resolution happens only after the user enabled approved-remote mode and allowlisted that exact host, i.e. only for a destination the user already opted into; it is skipped for IP literals and never happens offline. MG-171 consent gates the request itself, and resolution occurs inside the transport after consent was checked.
- Q: Which private ranges can a local profile approve? → A: Only 10/8, 172.16/12, 192.168/16 and IPv6 unique-local fc00::/7, as exact IP literal plus port. Host names, link-local (incl. 169.254.169.254 metadata), carrier-grade NAT, multicast and unspecified addresses are never approvable.
- Q: Are local profiles allowed over plain HTTP? → A: Yes (LM Studio serves HTTP on the LAN); HTTPS also works. The address must be canonical and match exactly.
- Q: How is "TLS bypass disabled" demonstrated without a certificate infrastructure? → A: The transport applies an explicit verify-peer, TLS 1.2+ configuration (asserted by a test), a TLS request to a plain local listener must fail with no body, and a source scan proves no verification-bypass constructs exist in `src/`.
- Q: How are re-resolution (DNS rebinding after the check) risks handled? → A: Recorded as a residual risk in the threat register; full IP pinning with SNI is out of scope for Qt's network stack in this feature.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - No address trickery reaches the network (Priority: P1)

Whatever way an endpoint is written, MidiGenesis contacts only what the user approved. Alternative
spellings of addresses (integer, hexadecimal, octal or shortened IPv4, padded IPv6, IPv4 embedded in
IPv6), look-alike international host names, percent-encoded host names and credentials in the URL
are refused with a specific reason before any connection.

**Why this priority**: These are the classic ways to make an allowlist or loopback rule mean
something other than what the user read.

**Independent Test**: A table of surprising endpoints, each refused with its expected reason; the
canonical forms of the same approved endpoints still pass.

**Acceptance Scenarios**:

1. **Given** local-only mode, **When** the endpoint is `http://2130706433:1234/v1` (127.0.0.1 written as an integer), **Then** it is refused as a non-canonical address.
2. **Given** approved-remote mode with `api.anthropic.com` allowlisted, **When** the host uses a look-alike non-ASCII character, **Then** it is refused as not allowlisted.
3. **Given** any mode, **When** the URL carries credentials, **Then** it is refused.

---

### User Story 2 - Only the approved destinations, over the approved transport (Priority: P1)

The official Anthropic API is reachable only over HTTPS on its standard port after the user adds it;
a compatible provider only over HTTPS on a host and port the user added; plain HTTP only to this
machine (loopback). TLS certificate verification is always on and cannot be switched off; redirects
are never followed.

**Why this priority**: Defines the complete set of allowed destinations.

**Independent Test**: Policy table for allowed/refused destinations; a TLS request to a non-TLS
local listener fails instead of degrading; a redirect is refused and its target never contacted;
the source tree contains no certificate-verification bypass.

**Acceptance Scenarios**:

1. **Given** approved-remote mode with a compatible host added, **When** it is requested over HTTP, **Then** it is refused (HTTPS required).
2. **Given** a TLS request, **When** the peer cannot complete a verified TLS handshake, **Then** the request fails and nothing is returned as a result.

---

### User Story 3 - A local model on my home network, on purpose (Priority: P2)

A user who runs a local model server on another computer in their home or studio network (for
example `192.168.1.20:1234`) can approve exactly that address and port as a "local profile". Without
that approval, private-network addresses are refused; the approval never opens public hosts or
special-purpose ranges (link-local, metadata, carrier-grade NAT, multicast).

**Why this priority**: Supports a common LM Studio set-up without weakening the default.

**Independent Test**: Private address refused without profile, accepted with the exact host and port,
refused on another port or host; profiles persist in per-user settings; special-purpose addresses stay
refused even if listed.

**Acceptance Scenarios**:

1. **Given** local-only mode and a profile for `192.168.1.20:1234`, **When** `http://192.168.1.20:1234/v1` is requested, **Then** it is allowed as an approved local profile.
2. **Given** the same profile, **When** `http://192.168.1.20:9999/v1` is requested, **Then** it is refused.

---

### User Story 4 - Names cannot be rebound to private addresses (Priority: P1)

When an allowlisted remote host name is about to be contacted, its resolved addresses are checked;
if any resolves to a loopback, private, link-local or otherwise special address (DNS rebinding /
SSRF), the request is refused without connecting. A name that should mean "this machine" must
resolve only to loopback.

**Why this priority**: Closes the planned threat-model mitigation for spoofed endpoints (T07).

**Independent Test**: Injected resolution results; a rebinding answer leads to refusal with zero
connections.

**Acceptance Scenarios**:

1. **Given** an allowlisted name resolving to `127.0.0.1`, **When** a request is attempted, **Then** it is refused as resolving to a private address and no connection is made.
2. **Given** a name with no resolution result, **When** a request is attempted, **Then** it is refused as a resolution failure.

### Edge Cases

- Trailing dot and upper-case host names of approved hosts remain accepted (historical behaviour).
- IPv6 loopback written canonically (`[::1]`) remains accepted.
- An approved local profile for a public host name or a special-purpose address has no effect.
- Invalid stored local profiles revert the whole network configuration to offline (as for invalid allowlists).
- Resolution happens only after the policy already allowed the endpoint and only for host names, never for IP literals.
- Residual risk: the operating system may resolve again when connecting; the window is recorded in the threat model.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: IP-literal hosts MUST be written canonically; any other spelling is refused (`net.noncanonical_address`); IPv4-mapped IPv6 addresses are refused (`net.mapped_address`).
- **FR-002**: Host names MUST be compared in their ASCII-compatible (punycode) form so look-alike international names never match an allowlist entry; percent-encoded host names are refused.
- **FR-003**: Plain HTTP MUST be accepted only for loopback endpoints and approved local profiles; remote providers require HTTPS on an exactly allowlisted host and port (existing rules preserved).
- **FR-004**: A local profile (host, port, label) MUST allow exactly that private-network IP literal (10/8, 172.16/12, 192.168/16, fc00::/7) and port, in local-only and approved-remote modes, with code `net.ok_local_profile`; profiles never allow public, link-local, carrier-grade NAT, multicast or unspecified addresses; profiles persist in per-user settings.
- **FR-005**: Before contacting an allowlisted host name (and a loopback host name), the resolved addresses MUST be checked: any non-public address for a remote name, or any non-loopback address for a loopback name, refuses with `net.resolved_private`; no result refuses with `net.dns_failed`; no connection is made in either case.
- **FR-006**: TLS peer verification MUST be enforced (verify peer, TLS 1.2 or later) for every HTTPS provider request; the product source MUST contain no certificate-error suppression or verification bypass.
- **FR-007**: Redirects MUST never be followed (existing), and a redirect response is reported as a policy refusal.
- **FR-008**: All historical MG-139 policy decisions and reason codes MUST be preserved.
- **FR-009**: The threat register mitigation "DNS resolution and SSRF checks on the resolved address" (T07, MG-170) MUST be marked implemented with real test names, and the residual re-resolution window recorded.

### Key Entities

- **Local profile**: user-approved private-network endpoint (host literal, port, label).
- **Resolution check**: the decision taken on the resolved addresses of a host name.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of a table of at least 15 surprising endpoints is refused with the expected reason, and the canonical approved endpoints in the same table are accepted.
- **SC-002**: 0 connections in rebinding, resolution-failure and non-canonical tests.
- **SC-003**: 0 occurrences of certificate-verification bypass constructs in the product source.
- **SC-004**: All historical policy tests keep passing unchanged.

## Assumptions

- Non-goals: certificate pinning, proxy support, a UI to manage local profiles (MG-172), consent (MG-171).
- Resolution in tests is injected; no real DNS lookup of remote names happens in tests.
- A TLS test against a local listener proves failure on an unverifiable handshake; a full positive TLS test would need a trusted certificate and is out of scope (no certificate generation in the repository).
