# Feature Specification: Redirect targets and relay hosts are judged by the allowlist

**Feature Branch**: `feat/g003-privacy` (group branch; spec folder `1358-mg-1358-privacy-provider-piano-roll-system-guard`)

**Created**: 2026-12-19

**Status**: Draft

**Input**: User description: "MG-1358 Privacy/provider: piano roll, system: guard. AC-1: enforce host allowlist redirect:
redirect to a non-allowlisted host refused and no relay endpoint allowed. Test
backlog.cap_0072.ac01_enforce_host_allowlist_redirect [fail: Checking only the first host]."

## Context

Every AI request, including the AI actions started from the piano roll, goes through one guarded transport. It checks
the endpoint the person configured against the network mode and the provider allowlist, and it never follows an HTTP
redirect (`net.redirect`). Two gaps remain:

1. The refusal of a redirect does not judge where the redirect pointed. A check that looks only at the first host of a
   request cannot tell the person that a provider tried to send the request to a host outside the allowlist.
2. A public relay or tunnel host (ngrok, Cloudflare quick tunnels, localtunnel and similar; MG-660 keeps the list) is
   accepted when the person allowlists it. Such a host forwards the request to a computer nobody can see, so the studio
   only warns about it today.

## Clarifications

### Session 2026-12-19

Autonomous run (lead brief: documented defaults, no owner questions; the conservative option where security is involved).

- Q: Is a redirect to an allowlisted host followed? → A: no. Redirects are never followed (MG-139 FR-007 stays); the
  target is judged so the refusal names it and whether it is outside the allowlist or a relay host.
- Q: Is a relay host refused even when the person allowlisted it, or only warned about? → A: refused in every network
  mode, with its own code (`net.relay_endpoint`) and a reason naming the relay service; the conservative option.
- Q: Are loopback names that merely contain a relay name (e.g. `localhost.run`) treated as loopback? → A: no; only
  `localhost` and loopback addresses are loopback; `localhost.run` is a relay host and is refused.
- Q: What happens to a relay host already saved in the person's allowlist? → A: the saved entry is kept unchanged (no
  silent edit of the person's settings); every request to it is refused with `net.relay_endpoint` and its reason.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A redirect elsewhere is refused and named (Priority: P1)

A provider (or something pretending to be one) answers a request with a redirect to another host. The request is not
followed, the other host is never contacted, and the refusal says where the redirect pointed and why that host is not
allowed (not in the allowlist, not allowed in this network mode, or a relay host).

**Why this priority**: it is the acceptance item; a guard that judges only the first host would miss the second.

**Independent Test**: a fake provider on 127.0.0.1 answers with redirects to several targets; a second fake server must
receive no connection.

**Acceptance Scenarios**:

1. **Given** approved-remote mode with an allowlist, **When** the provider answers 301, 302, 307 or 308 with a target
   outside the allowlist, **Then** the request fails with `net.redirect`, the failure names the target host and its
   decision `net.not_allowlisted`, and the target is never contacted.
2. **Given** a redirect target on a relay host (even one the person allowlisted), **Then** the decision for the target
   is `net.relay_endpoint`.
3. **Given** a redirect target that the allowlist would accept, **Then** the request is still refused (`net.redirect`,
   never followed), and the failure says the target was allowed but redirects are not followed.
4. **Given** a planted guard that judges only the first host, **Then** the check fails (the target's decision is
   missing).

### User Story 2 - No relay endpoint is allowed (Priority: P1)

**Acceptance Scenarios**:

1. **Given** an allowlist with a normal provider first and a relay host second, **When** the relay host is used as an
   endpoint, **Then** it is refused with `net.relay_endpoint` and nothing is sent; the normal provider stays allowed.
2. **Given** relay host spellings in different letter case, with a trailing dot or as a deeper subdomain, **Then** each
   is refused.
3. **Given** a host whose name only ends with a relay name without a dot boundary (e.g. `notngrok.io`), **Then** it is
   judged by the allowlist as before (not a relay).

### Edge Cases

- A redirect without a target (no Location) is refused as before, with no target decision.
- A relative redirect target is resolved against the request's address before it is judged.
- A redirect target with an invalid address is judged `net.bad_url`.
- The request is not repeated after a redirect (no automatic resend).
- A relay host saved earlier in the allowlist stays in the saved settings but is refused at every use.

## Requirements *(mandatory)*

- **FR-001**: The transport MUST NOT follow redirects (unchanged).
- **FR-002**: For every redirect answer the transport MUST judge the target with the same network rules as a configured
  endpoint, and record the target host and that decision with the refusal.
- **FR-003**: The refusal text MUST name the target host and its decision code, and never contain credentials or the
  request body.
- **FR-004**: Endpoints on public relay or tunnel hosts (the MG-660 list, matched on whole name labels) MUST be refused
  with `net.relay_endpoint` in every network mode, before the allowlist is consulted.
- **FR-005**: The judgement MUST cover every host involved (the configured endpoint and each redirect target), not only
  the first.
- **FR-006**: The check MUST use fake servers on 127.0.0.1 and host names that are never resolved or contacted.

### Key Entities

- **Redirect target**: the absolute address the redirect pointed to (resolved against the request), its host and its
  policy decision.
- **Relay host list**: the MG-660 list of public relay and tunnel name suffixes (unchanged).

## Success Criteria *(mandatory)*

- **SC-001**: 4 of 4 redirect statuses to a host outside the allowlist are refused with the target's decision recorded;
  the target server gets 0 connections.
- **SC-002**: 100% of the relay spellings in the check are refused; 0 non-relay look-alikes are refused as relay.
- **SC-003**: The planted first-host-only guard fails the check.

## Assumptions

- The relay list is the existing MG-660 list; keeping it current is MG-660's concern.
- AI actions from the piano roll use the shared transport; no piano-roll-specific network path exists.
- No new setting is added to permit relay hosts.
