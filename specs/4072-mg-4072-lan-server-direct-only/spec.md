# Feature Specification: A request to an approved LAN server never goes through a proxy, and every non-public address range is refused

**Feature Branch**: `fix/mg-4072-lan-server-direct-only`

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-4072, from the re-check of MG-170 (C:/GIT/MidiGenesis-tmp/rechecks/MG-170.md, findings G2, G3 and G4). Ledger
acceptance: AC-1 with a system proxy set, a chat request to an approved LAN server makes no connection to the proxy
[planted: loopback only]; AC-2 one case per reserved range and embedded IPv4 form gives `net.resolved_private`; AC-3 the
table asserts the exact reason for each refused spelling.

## Clarifications

### Session 2026-12-22

- Q: Do the newly refused ranges also apply when the person writes the address itself as the remote host (a literal), not
  only when a name resolves there? → A: Yes, both: the same non-public rule judges literals (refused `net.private_address`,
  as today for other private literals) and resolved addresses (`net.resolved_private`) (FR-003).
- Q: Must the direct path for a LAN server also cover streamed chat requests and the model list? → A: Yes, every request
  the policy admitted as a LAN server goes direct, whatever its method or streaming; the model list already does (FR-001).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A song request to my LAN model server goes straight to it (Priority: P1)

A person runs a model server on another computer in their home network and approves exactly that address in Models >
Network mode (a LAN server, "Local only" mode). Their computer also has a system proxy (set by an office VPN, a filter or
a debugging tool). Today the model list goes straight to the LAN server, but the chat request, which carries the song
prompt and an optional access token, is handed to the proxy, often in plain text. After this change the chat request goes
straight to the approved address too, as requests to this computer already do (MG-1196).

**Why this priority**: the prompt and the token leave on a path the person never approved; this is the one finding that
can send data somewhere else.

**Independent Test**: with a stand-in proxy on this computer set as the proxy, the transport's choice for a request to an
approved LAN server is "direct", and the stand-in proxy receives no connection; an approved remote host still uses the
proxy (control).

**Acceptance Scenarios**:

1. **Given** a system or application proxy and an approved LAN server, **When** the studio sends a chat request to that
   server, **Then** the proxy receives no connection and the request goes to the approved address itself.
2. **Given** the same proxy and a request to this computer, **When** it is sent, **Then** it still goes direct (no change).
3. **Given** the same proxy and an approved remote host, **When** a request is sent, **Then** it still uses this
   computer's proxy settings (no change; MG-1365's ruling: the default stays "no proxy" for this computer, and a proxy
   option for remote hosts waits for the owner).
4. **Given** the planted fault "direct for loopback only" (today's code), **When** the same check runs, **Then** it fails.

---

### User Story 2 - An approved host name that leads to a reserved address is refused (Priority: P2)

A person approves a remote host by name. If that name resolves to an address that is not on the public internet (a
reserved, benchmarking, future-use, broadcast or deprecated site-local range, or an IPv6 address that carries a private
IPv4 address inside it), the request is refused before any connection, with the same reason as other private addresses.

**Why this priority**: the policy promises "any non-public address" is refused; some ranges slip through today. The
certificate check still stands behind it, so nothing leaks by itself.

**Independent Test**: one row per range and per embedded-IPv4 form in the resolved-address table gives
`net.resolved_private`; public addresses (including a public IPv4 address carried inside NAT64 or 6to4) still pass.

**Acceptance Scenarios**:

1. **Given** an allowlisted name that resolves into 0.0.0.0/8, 192.0.0.0/24, 198.18.0.0/15, 240.0.0.0/4 (with
   255.255.255.255) or fec0::/10, **When** a request is made, **Then** it is refused with `net.resolved_private` and no
   network object is made.
2. **Given** a name that resolves to 64:ff9b::/96 (NAT64) or 2002::/16 (6to4) carrying a non-public IPv4 address (for
   example 64:ff9b::a00:1, which is 10.0.0.1), **When** a request is made, **Then** it is refused with
   `net.resolved_private`.
3. **Given** the same forms carrying a public IPv4 address, **When** a request is made, **Then** the address check passes
   as for that public address.

---

### User Story 3 - Every refused spelling and the failed lookup name their exact reason (Priority: P3)

The endpoint-policy table names the exact reason for every refused URL spelling, so a reviewer can see which rule refused
it; a request whose name cannot be resolved is refused with `net.dns_failed` through the transport itself, with no network
object made.

**Why this priority**: a test that accepts any refusal code cannot tell a wrong rule from the right one (G4).

**Independent Test**: the table has no row that accepts any code; a transport call with a planted resolver that returns
nothing gives `net.dns_failed` and the network-object count does not move.

**Acceptance Scenarios**:

1. **Given** the policy table, **When** it runs, **Then** each refused spelling is checked against one exact code.
2. **Given** a transport call whose planted resolver returns no address, **When** it runs, **Then** the result is
   `net.dns_failed` and no network object was made.

### Edge Cases

- A LAN server written as a host name (not a literal): not possible; a LAN server is approved only as a literal private
  address (MG-170 FR-004), so the direct path applies to literals only.
- IPv4-mapped IPv6 literals (::ffff:a.b.c.d) are already refused as written (`net.mapped_address`); resolved mapped
  addresses keep today's handling.
- Teredo (2001::/32) and other tunnel forms whose IPv4 address is hidden are out of scope (named, not changed).
- 64:ff9b:1::/48 (local-use NAT64) is out of scope (named, not changed).
- A proxy that the operating system itself forces on all traffic cannot be bypassed by an application; the requirement is
  only that the studio never asks for one.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A request that the policy admitted as an approved LAN server MUST be sent directly to that address, never
  through a system or application proxy, for every method (GET and POST, streamed or not).
- **FR-002**: Requests to this computer MUST keep going direct, and requests to approved remote hosts MUST keep this
  computer's proxy settings (no change; MG-1365 ruling, MG-1196 default).
- **FR-003**: The resolved-address check MUST treat as non-public: 0.0.0.0/8, 192.0.0.0/24, 198.18.0.0/15, 240.0.0.0/4
  (including 255.255.255.255), fec0::/10, and 64:ff9b::/96 or 2002::/16 addresses whose embedded IPv4 address is
  non-public; a name resolving there is refused with `net.resolved_private`, and a remote host written as such a literal
  with `net.private_address`, both before any connection.
- **FR-004**: NAT64 (64:ff9b::/96) and 6to4 (2002::/16) addresses whose embedded IPv4 address is public MUST be judged as
  that public address (not refused by this change).
- **FR-005**: The endpoint-policy table MUST check one exact reason code per refused spelling (no "any code" rows).
- **FR-006**: A transport call whose name lookup returns nothing MUST be refused with `net.dns_failed` and make no network
  object; a test MUST show it through the transport, not only the helper.
- **FR-007**: The change MUST NOT touch the address pinning or resolution handling of MG-3906; in the transport only the
  proxy choice changes.
- **FR-008**: Tests MUST make no outbound connection: only planted loopback servers, a stand-in loopback proxy, planted
  resolvers and in-test addresses; no provider, no key. The LAN server address is never contacted; AC-1 is shown on the
  transport's proxy choice for that decision together with the stand-in proxy (see Assumptions).

### Key Entities

- **Policy decision**: the admitted endpoint and its code (`net.ok_loopback`, `net.ok_local_profile`,
  `net.ok_allowlisted`) that decides whether the request may go through a proxy.
- **Resolved address**: each address a name resolves to, checked before any connection.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For an approved LAN server, 0 connections reach the stand-in proxy and the transport's choice is direct;
  for an approved remote host the choice still uses the proxy (1 control case).
- **SC-002**: Each of the 7 ranges and forms of FR-003 has its own case giving `net.resolved_private` (at least 9 cases,
  with 255.255.255.255 and one embedded case per form), and at least 2 public embedded cases pass.
- **SC-003**: 0 rows of the policy table accept any code; every refused spelling (today 14, at least 15 after this change)
  is checked against one code.
- **SC-004**: Each planted fault makes its test fail: direct for loopback only (AC-1), the new ranges left out (AC-2), the
  carried IPv4 address of NAT64/6to4 not read (AC-2).

### Traceability

| Ledger | Story | Requirements | Success |
|---|---|---|---|
| AC-1 | US1 | FR-001, FR-002, FR-007, FR-008 | SC-001, SC-004 |
| AC-2 | US2 | FR-003, FR-004 | SC-002, SC-004 |
| AC-3 | US3 | FR-005, FR-006 | SC-003 |

## Assumptions

- In a test process the live-call guard (MG-3774) refuses a real LAN address before any network object, and a direct
  connection to a LAN address would leave the machine; so the LAN request is never actually sent in tests. AC-1 is shown on
  the one proxy choice the transport uses for every request (the same function, read by the transport line), with the
  stand-in proxy set, and the loopback request and the remote control go through the transport end to end as today.
- MG-1365's ruling (00-RULINGS.md: "the default stays 'no proxy' (MG-1196)") is kept: this change only widens "no proxy"
  from this computer to the LAN servers the person approved by address; no proxy option is added or reversed.
- Public NAT64/6to4 addresses stay allowed because the policy refuses only non-public destinations.
