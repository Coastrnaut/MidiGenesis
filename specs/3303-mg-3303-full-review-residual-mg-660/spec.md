# Feature Specification: No redirect or relay on any transport path (full-review residual near MG-660)

**Feature Branch**: `feat/r7-g005-privacy` (spec folder `specs/3303-mg-3303-full-review-residual-mg-660`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-3303, full-review residual near MG-660. AC-1: These tested paths do not prove absence
of redirects/relays in all transports. [covered eng-e1-remainder-receipts:61]" Started under owner decisions 311 and 323
(group R7-G005).

## Clarifications

### Session 2026-12-22

Autonomous run (CLAUDE.md "work autonomously"): each answer is the recommended default, recorded as a reversible lead
decision.

- Q: Which files does the census read? → A: The product sources `src/` and `include/` (every .cpp and .h); tools and
  tests are not product transports and are left out. Comment lines are skipped so a comment naming a class is not a hit.
- Q: Which places are allowed? → A: `src/qt/llm.cpp` (the guarded transport: web request manager and the one-attempt
  plain GET socket) and `src/qt/netpolicy.cpp` (name lookup for the resolved-address check only); any other file fails.
- Q: How is a manager's redirect setting proven? → A: In the allowed transport file, the number of places that create a
  web request manager equals the number of places that set the manual (never follow) redirect policy, and no file sets
  another redirect policy.
- Q: Is a GET over HTTPS (a remote model listing) a separate transport path to test? → A: No separate live test: it uses
  the same web request manager as the POST (the census proves its never-follow setting), and the tests use loopback
  plain HTTP only, where a GET takes the one-attempt socket path; the three tested paths are plain GET, POST and
  streaming POST.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Only one place opens connections (Priority: P1)

A reviewer wants to know that no part of the product can open a network connection outside the one guarded transport
that applies the network policy, so the redirect and relay rules cannot be bypassed by a second connection path.

**Why this priority**: per-path tests prove nothing about a path nobody tested; the census closes that gap.

**Independent Test**: a census of the product sources lists every file that creates a network object; exactly the
guarded transport is listed, and every web request manager there is set never to follow redirects. Planting a network
object in another file, or a manager that follows redirects, makes the census fail.

**Acceptance Scenarios**:

1. **Given** the product sources, **When** the census runs, **Then** network objects are created only in the guarded
   transport, and each of its web request managers refuses to follow redirects.
2. **Given** a planted copy with a network object in another source file, **When** the census runs on it, **Then** it
   fails naming that file.
3. **Given** a planted copy where a web request manager follows redirects, **When** the census runs on it, **Then** it
   fails.

---

### User Story 2 - Every transport path refuses a redirect (Priority: P1)

Each way the guarded transport sends (a plain local GET used to list local models, a POST, a streaming POST) meets a
server that answers with a redirect. Each ends with the redirect refusal, and the address the redirect pointed to
receives no connection at all.

**Independent Test**: loopback fake servers only: the first answers 302 with a Location pointing at a second fake
server; for each path the result is the `net.redirect` refusal and the second server counts 0 connections.

**Acceptance Scenarios**:

1. **Given** a plain local GET, **When** the server answers 302, **Then** the request ends refused and the target
   counts 0 connections.
2. **Given** a POST, and a streaming POST, **When** the server answers 302 (and 307), **Then** each ends refused and the
   target counts 0 connections, and the body is not sent again.

---

### User Story 3 - A relay host is refused on every path (Priority: P2)

A public relay or tunnel host (a host on the network policy's relay list, MG-1358) placed in the allowlist is refused before any connection on every path (GET and POST,
plain and streaming).

**Independent Test**: for each path, a request to a relay host name (never resolved) is refused before any connection
and no fake server counts a connection.

### Edge Cases

- A redirect whose target is itself allowed is still not followed.
- A Location header that is empty or missing on a 3xx answer is not followed either (the status alone ends the request
  as today).
- The Claude Code program route makes its own connections outside the product's transport; it is announced as such
  (MG-3799, "not counted") and is out of scope here.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A census MUST list every product source file that creates a network object (web request managers, TCP,
  TLS or UDP sockets, servers, name lookups) and MUST pass only when the list is exactly the guarded transport and its
  network policy (name lookup only).
- **FR-002**: The census MUST check that every web request manager the guarded transport creates is set never to follow
  redirects.
- **FR-003**: The census MUST fail on two planted copies: a network object in another file, and a manager without the
  never-follow setting.
- **FR-004**: For each transport path (plain local GET, POST, streaming POST), a 301, 302, 307 or 308 answer MUST end the request with
  the `net.redirect` refusal and the redirect target MUST receive 0 connections; the body is never sent a second time.
- **FR-005**: For each transport path, a relay host MUST be refused before any connection.
- **FR-006**: Every test uses loopback fake servers and never resolves or contacts a real host.

### Key Entities

- **Transport path**: plain local GET, POST, streaming POST of the guarded transport.
- **Network object census**: the list of product files creating network objects.

## Success Criteria *(mandatory)*

- **SC-001**: The census lists exactly the guarded transport (and its policy's name lookup); 2 of 2 planted copies fail.
- **SC-002**: 3 of 3 transport paths refuse each of the 4 redirect statuses with 0 connections to the target and exactly
  1 request at the first server per send.
- **SC-003**: 3 of 3 transport paths refuse a relay host with 0 connections.
- **SC-004**: 0 real hosts resolved or contacted by the tests.

## Assumptions

- The guarded transport (MG-168) is the only product transport; MG-1358 already refuses redirects on POST; this residual
  proves the rest and adds the census.
- HTTPS paths share the same code after the TLS setup; the test uses plain loopback HTTP for the same request paths.
