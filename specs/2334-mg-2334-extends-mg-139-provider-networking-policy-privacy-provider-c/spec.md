# Feature Specification: Consent for a model server on another computer, and connecting only to the checked address (MG-2334)

**Feature Branch**: `feat/spec-ahead-1` (spec directory `2334-mg-2334-extends-mg-139-provider-networking-policy-privacy-provider-c`)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-2334 (R8-061; units P-E-0182, RR20-0008), a rule-8 addition to the passed MG-139 provider networking
policy, started under owner decisions 311 and 323. AC-1: ask consent for a non-loopback local provider at the consent
dialog (`backlog.r8_061.ac01`). AC-2: connect only to the checked address at the provider call (`backlog.r8_061.ac02`).
Both tests must fail when the MG-139 behaviour is put back to its passed state.

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: Which text version does the local-network consent carry? → A: A new version 3 (`kLanConsentTextVersion`), after
  the cloud text (1) and the this-computer text (2); grants recorded under 1 or 2 for a local-network address are asked
  for again.
- Q: How are two addresses compared? → A: As a (scheme, host, port) triple in the consent key's normal form (lower case,
  trailing dot removed, IPv6 without brackets, default port written out), never as raw strings; paths and queries are
  ignored.
- Q: Who supplies the checked address? → A: The provider chain, from its consent request, when a consent gate is used;
  a caller may also set it directly on the provider configuration. The studio window's embedded consent path is wired
  in a GUI split.
- Q: Does the "unencrypted" notice apply to HTTPS local-network servers? → A: No; it appears only for HTTP. HTTPS keeps
  MG-170's certificate checks and gets the "another computer" text without the notice.
- Q: What does the refusal for a mismatch show? → A: Both addresses as host:port (no user name, password, path or query)
  and the words "nothing was sent".

## Background

A "local provider" is an OpenAI-compatible model server the person runs themselves, such as LM Studio. On this computer
(loopback) it needs no consent unless the person asks for it (MG-486). MG-170 lets the person approve a model server on
another computer in their studio network, by its exact private address and port (a local-network profile). Requests to
it leave this computer, so consent is already required, but the consent the person sees is the one written for a cloud
provider: it does not say the destination is another computer, that requests travel over plain, unencrypted HTTP on
the local network, or that the note about the server's own prompt log was read from the LM Studio settings of this
computer, not of the other one.

The consent check given to a provider answers only "is there a grant?". It does not say for which address. The grant is
looked up from the person's provider settings, while the request goes to the address in the provider's own
configuration. If the two differ (settings edited after the provider was built, a second provider sharing a check), a
grant for one address can let a request reach another.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Consent that says the server is another computer (Priority: P1)

The person approves a local-network profile for a model server at 192.168.1.20:1234 and starts AI work. Before any
request, the consent request names the exact address, says it is another computer on their local network, says the
request and the song data travel unencrypted over the local network, lists the same data categories as for a server on
this computer (including the plan that `studio critique s5a` sends), and says that server may keep its own log that
MidiGenesis cannot see. Nothing is sent until the person agrees.

**Why this priority**: AC-1; consent that misdescribes where data goes is not informed consent.

**Independent Test**: build the consent request for a planted local-network profile and compare its texts; then send
without a grant and observe a `consent.required` refusal with no network object created.

**Acceptance Scenarios**:

1. **Given** a local-network profile for `http://192.168.1.20:1234/v1`, **When** the consent request is built, **Then**
   its destination is `http://192.168.1.20:1234`, its description says "another computer on your local network" and
   "unencrypted", its data categories equal those for a server on this computer, and its log note says the other
   computer's server may keep its own prompt log and that it was not checked.
2. **Given** no grant, **When** chat, model listing or a tool round is attempted, **Then** each is refused with
   `consent.required` before any name lookup or connection, under either loopback consent policy (exempt or require).
3. **Given** a persistent grant recorded for that address under the earlier (cloud) consent text, **When** a request is
   attempted, **Then** consent is asked again, because the text the person agreed to has changed.
4. **Given** a server on this computer (loopback), **When** its consent request is built, **Then** it is unchanged from
   MG-1196 (old route).

---

### User Story 2 - A request goes only to the address the consent was given for (Priority: P1)

A provider is given the address the person consented to. Just before a request leaves, the destination the networking
policy admitted is compared with that address (scheme, host and port). If they differ, the request is refused and
nothing is sent, so a grant for one server can never carry a request to another.

**Why this priority**: AC-2; consent bound to nothing can be reused for a destination the person never saw.

**Independent Test**: a provider whose checked address is 192.168.1.20:1234 and whose configured URL is
192.168.1.21:1234 (both approved profiles, grant present) refuses with `net.unchecked_destination` and creates no
network object; with equal addresses the request passes every check up to the connection.

**Acceptance Scenarios**:

1. **Given** a checked address and a request URL whose host, port or scheme differs, **When** the request is about to be
   sent, **Then** it is refused with `net.unchecked_destination`, naming both addresses as host:port, before any name
   lookup or connection.
2. **Given** equal addresses, **When** the request is sent, **Then** it proceeds exactly as under MG-139 and MG-170.
3. **Given** a local-provider chain built with a consent gate whose consent request names a different address than the
   provider's configured URL, **When** the chain is built, **Then** building is refused with
   `factory.consent_destination_mismatch` and no provider exists.
4. **Given** a 3xx answer, **When** it arrives, **Then** it is never followed (MG-139 FR-007), so no request reaches an
   address other than the checked one.

### Edge Cases

- Address comparison uses the same normal form as the consent key: lower-case scheme and host, trailing dot removed,
  effective default port written out; `http://192.168.1.20:1234` and `HTTP://192.168.1.20:1234/v1/` are equal.
- A local-network profile is a canonical private IP literal (MG-170), so the address checked is the address connected;
  host names are never approved as profiles. Pinning a resolved host name to its checked address is MG-3906.
- No checked address supplied (older callers, tests, mock routes): the old route; behaviour exactly as in MG-139.
- Loopback servers keep their MG-486 policy; this feature changes neither the exemption nor the "require" choice.
- Model listing for a local-network server needs the same consent and the same address check as chat.
- Consent revoked while a request is in flight: cancelled as in MG-171; nothing is resent.
- The consent request and the refusal hold no credentials, no prompt text and no user name or password from a URL.
- An allowlisted public HTTPS compatible host (MG-139 approved remote) is not a local-network server: it keeps the
  cloud texts and version 1; only the checked-address rule applies to it.
- Mock and replay providers send nothing and need no address check; they never count as real models.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A consent request for a local-network server (a compatible provider whose host is a private-network IP
  literal of the MG-170 profile ranges: 10/8, 172.16/12, 192.168/16, fc00::/7) MUST state that the destination is
  another computer on the person's local network, give its exact address (scheme, host, port), and state that requests
  travel unencrypted when the scheme is HTTP.
- **FR-002**: Its data categories MUST be those used for a server on this computer (including the plan that
  `studio critique s5a` may send), and its log note MUST say the other computer's server may keep its own prompt log,
  which MidiGenesis did not check; the note MUST NOT report this computer's LM Studio setting as the other server's.
- **FR-003**: The consent text for such a server MUST carry its own text version (3), so a persistent grant given under
  an earlier text (1 or 2) is asked for again.
- **FR-004**: Every request to a non-loopback local provider (chat, model listing, each tool round) MUST be refused with
  `consent.required` before any name lookup or connection unless a grant exists, under every consent policy.
- **FR-005**: A provider request MAY carry the checked address; when it does, the request MUST be sent only if the
  destination admitted by the networking policy has the same scheme, host and port, and otherwise MUST be refused with
  `net.unchecked_destination` before any name lookup or connection. Addresses are compared as (scheme, host, port) in
  the consent key's normal form; the refusal names both as host:port and says nothing was sent.
- **FR-006**: A provider chain for a local provider built with a consent gate MUST give the provider the consent request's address as its
  checked address, and MUST refuse to build with `factory.consent_destination_mismatch` when that address differs from
  the provider's configured address.
- **FR-007**: Without a checked address, requests MUST behave exactly as in MG-139, MG-170 and MG-171, and their
  existing tests MUST pass unchanged; loopback consent requests MUST stay as in MG-1196.
- **FR-008**: Consent requests, refusals and logs MUST hold no credentials, prompt text, or URL user name or password.
- **FR-009**: Tests MUST make zero outbound connections: private addresses are only judged and stopped by the planted
  live-call guard or an earlier check, never connected; loopback stand-ins and planted resolvers only.

### Key Entities

- **Local-network server**: a local provider at an approved MG-170 profile address (private IP literal and port).
- **Checked address**: the scheme, host and port the person consented to; carried by the provider request.
- **Consent request (local network)**: destination, "another computer" description, unencrypted notice, data
  categories, unchecked-log note, its own text version.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For a planted local-network profile, 100% of the required statements (another computer, exact address,
  unencrypted, data categories, unchecked log) appear in the consent request, and 0 statements claim this computer's
  log setting.
- **SC-002**: Without a grant, 0 network objects are created for chat, model listing and tool rounds to that server.
- **SC-003**: For a table of at least 6 mismatched address pairs (host, port, scheme, IPv6 form, trailing dot, case),
  100% are refused with `net.unchecked_destination` and equal pairs are admitted.
- **SC-004**: All existing MG-139, MG-170, MG-171, MG-486 and MG-1196 tests pass unchanged.
- **SC-005**: With the MG-139 behaviour restored (cloud consent text, no address check), `backlog.r8_061.ac01` and
  `backlog.r8_061.ac02` fail.

## Traceability

- AC-1 → User Story 1, FR-001..FR-004, SC-001, SC-002. AC-2 → User Story 2, FR-005, FR-006, SC-003.
  Old route → FR-007, SC-004. Privacy → FR-008, FR-009. Planted revert → SC-005.

## Dependencies and shared code

- Extends MG-139 (pass); builds on MG-170 local-network profiles, MG-171 consent, MG-486 consent policy and MG-1196
  local consent text.
- Shares the guarded transport request with MG-2335 (destination allowlist judged at send time). The two features add
  separate fields and separate tests to the same transport files.
- Connection pinning to resolved addresses of host names is MG-3906.

## Assumptions

- The consent dialog shows the consent request's description text; changing the studio window's dialog layout (for
  example a warning icon for "unencrypted") is a GUI split for the studio window slot (new id).
- The studio window's embedded consent path (main window, provider studio) passes the checked address through the
  provider chain options; wiring it in the window code is the same GUI split.
- HTTPS local-network servers are allowed by MG-170 only as profiles too; the "unencrypted" notice is shown only for HTTP.
