# Feature Specification: Destination allowlist judged at send time, every tool round (MG-2335)

**Feature Branch**: `feat/spec-ahead-1` (spec directory `2335-mg-2335-extends-mg-139-provider-networking-policy`)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-2335 (R8-062; unit R-IDEA-7764), a rule-8 addition to the passed MG-139 provider networking policy,
started under owner decisions 311 and 323. AC-1: tool-time destination allowlist with strict host matching and redirect
refusal; test `backlog.r8_062.ac01`, which must fail when the MG-139 behaviour is put back to its passed state.

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: Is the live settings check on by default for every provider, or opt-in per caller? → A: Opt-in per caller. A
  caller that supplies a live source gets the tool-time check; callers that do not (tests, the studio CLI host that pins
  local-only mode, older code) keep the MG-139 route. The provider chain gains an option to supply it; turning it on in
  the studio window is a GUI split (studio window slot, new id).
- Q: How often are the live settings read? → A: Once per request, immediately before the policy decision of that
  request (so once per tool round); never cached between requests.
- Q: Which reason code does a tool-time refusal carry? → A: The live decision's own MG-139/MG-170 code (for example
  `net.offline`, `net.not_allowlisted`, `net.port`, `net.local_only`); the reason text adds that the network settings
  changed after the work started, and the result marks the refusal as a tool-time refusal.
- Q: Does a settings change abort a round already on the wire? → A: No. Only explicit cancel and consent revocation
  abort a request in flight (MG-171); the change takes effect from the next request.
- Q: In what order do the checks run? → A: Set-up policy, then live policy, then the live-call guard and resolved-address
  checks (MG-3774, MG-170), then the connection; a refusal at any step sends nothing.

## Background

MG-139 gave MidiGenesis three network modes (offline by default, local only, approved remote), an explicit allowlist of
HTTPS provider hosts and a rule that redirects are never followed. MG-170 added approved local-network profiles and
resolved-address checks. Every request is judged by that policy before any connection is made.

The policy is judged against a copy of the person's network settings taken when the provider was set up. A provider
can live a long time: a full-song run or a tool loop (one model request per tool round, up to the loop's round limit)
can run for many minutes. If the person switches networking off, removes a host from the allowlist or removes a
local-network profile while that work runs, later requests and later tool rounds are still judged against the old copy
and may still go out. "Tool time" means the moment each request, and each round of a tool loop, is about to be sent:
the destination must be allowed by the settings in force at that moment.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Turning networking off stops the next round (Priority: P1)

A person starts a tool-using session with an allowlisted provider. While it runs they switch networking to offline (or
remove the host from the allowlist, or remove the local-network profile it uses). The round that is already on the wire
finishes or is cancelled as today; no later round, retry or follow-up request reaches the provider.

**Why this priority**: AC-1; a withdrawn permission that is ignored until the run ends breaks the offline-by-default
promise and can spend money.

**Independent Test**: a scripted tool loop against a stand-in server on 127.0.0.1 with a live settings source; after
round 1 the planted source switches to offline; the stand-in records exactly one request and the loop ends with the
refusal.

**Acceptance Scenarios**:

1. **Given** a running tool loop whose destination is allowed, **When** the person switches networking to offline
   between round 1 and round 2, **Then** round 2 is refused before any connection with `net.offline`, the loop stops
   with that failure, and the stand-in server records exactly one request.
2. **Given** the same loop, **When** the host is removed from the allowlist, its allowlisted port is changed, or its
   local-network profile is removed between rounds, **Then** the next round is refused with `net.not_allowlisted`,
   `net.port` or `net.local_only` respectively, and nothing more is sent.
3. **Given** a refusal at tool time, **When** the loop ends, **Then** nothing is resent, no other provider or route is
   tried, and the person sees which rule refused the request and that the settings changed after the work started.

---

### User Story 2 - A wider live setting never widens a running session (Priority: P1)

A request is sent only when both the settings the provider was set up with and the settings in force at send time
allow its destination. Adding a host to the allowlist during a run does not let a provider that was set up for a
different host reach it.

**Why this priority**: AC-1 strictness; the live check may only narrow what was approved, never widen it.

**Independent Test**: a provider set up while the host was not allowlisted; the live source then allowlists it; the
request is still refused and the stand-in records nothing.

**Acceptance Scenarios**:

1. **Given** settings at set-up that refuse a destination, **When** the live settings allow it, **Then** the request is
   refused with the set-up decision's code and nothing is sent.
2. **Given** both settings allow the destination, **When** the request is sent, **Then** it behaves exactly as under
   MG-139 (same codes, same TLS and redirect rules).

---

### User Story 3 - Strict matching and redirect refusal hold in every round (Priority: P1)

In every round of a tool loop the destination is matched exactly as MG-139 and MG-170 define (host compared in its
ASCII form, exact host, exact port, no suffix, prefix or wildcard match, canonical IP literals only). A redirect answer
in any round is never followed: its target is judged, the round fails with `net.redirect` naming the target, and the
loop stops.

**Why this priority**: AC-1 names strict host matching and redirect refusal at tool time.

**Independent Test**: a stand-in server answers round 2 with a 307 to a look-alike host; the loop stops with
`net.redirect`, the look-alike is never contacted, and round 3 is never sent.

**Acceptance Scenarios**:

1. **Given** a tool loop whose second round is answered with a 3xx, **When** the answer arrives, **Then** the redirect
   is not followed, the failure names the target and the policy's decision for it, and no third round is sent.
2. **Given** live settings that allowlist `api.example.test`, **When** a round targets `api.example.test.evil.test`,
   `evil-api.example.test`, `API.EXAMPLE.TEST.` on another port, or an IDN look-alike, **Then** each is refused with the
   MG-139/MG-170 code (`net.not_allowlisted`, `net.port`), and the exact host on its port is allowed.

### Edge Cases

- The live settings cannot be read (missing, damaged, invalid): treated as offline with an empty allowlist (MG-139
  FR-012); the request is refused with `net.offline`.
- No live source supplied (older callers, tests, the studio CLI host that pins local-only mode): the old route, judged
  against the set-up copy exactly as in MG-139.
- A change made while a round is on the wire does not abort it; cancellation stays the existing explicit cancel.
- A refusal at tool time is a policy refusal before sending: it is never counted as sent, never charged, and never
  marked uncertain.
- The redirect target is judged by the same rule as the request (both the set-up copy and, when a source exists, the
  live settings must allow it); it is never resolved or contacted in either case.
- Local detection (MG-589) keeps its own fixed loopback settings and is outside this feature.
- Mock and replay providers send nothing and are unaffected; their results never count as real models.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A provider request MAY carry a live network settings source; when present, the destination MUST be
  judged at send time against both the set-up settings and the live settings, and sent only when both allow it.
- **FR-002**: When the live settings refuse a destination the set-up settings allowed, the request MUST be refused
  before any name lookup or connection, with the live decision's reason code, and the reason MUST say that the network
  settings changed after the work started. When both refuse, the set-up decision's code and reason are returned.
- **FR-003**: The live check MUST run for every request whose caller supplied a source: Claude messages, Claude batch
  calls, compatible chat requests, model listing, every round of a tool loop and every retry that the existing
  resilience rules permit.
- **FR-004**: A tool loop MUST stop at the first round refused by the policy or ended by a redirect, return that
  failure, and send no further round; nothing is resent automatically and no other provider or route is tried.
- **FR-005**: Host matching MUST stay exactly as MG-139 and MG-170 define it (ASCII form, case-insensitive, trailing dot
  ignored, exact host and exact port, canonical literals); the live check MUST NOT add wildcard, suffix or prefix rules.
- **FR-006**: A 3xx answer in any round MUST NOT be followed; its target MUST be judged with the settings that judged
  the request (the set-up copy and, when a source exists, the live settings) and named in the `net.redirect` failure.
- **FR-007**: Unreadable, missing or invalid live settings MUST be treated as offline with an empty allowlist.
- **FR-008**: Without a live source every request MUST behave exactly as in MG-139 and MG-170, and their existing tests
  MUST pass unchanged.
- **FR-009**: The live source MUST read only the person's per-user network settings; it MUST NOT read or log
  credentials, prompts or project files, and refusals MUST NOT contain any user name or password typed into a URL.
- **FR-011**: The live settings MUST be read once per request, immediately before that request's policy decision, and
  never cached between requests; the checks run in the order set-up policy, live policy, live-call guard and
  resolved-address checks, connection.
- **FR-012**: The live source MUST be opt-in per caller; the provider chain MUST offer an option to supply it, and a
  chain built without it MUST take the old route.
- **FR-010**: Tests MUST make zero outbound connections: stand-in servers on 127.0.0.1, planted resolvers and planted
  settings only.

### Key Entities

- **Set-up settings**: the copy of network mode, allowlist and local-network profiles taken when the provider was set up.
- **Live settings source**: an optional reader of the person's current network settings, consulted at send time.
- **Tool-time decision**: the policy decision for one request at send time, from both settings; refused when either
  refuses.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In a planted tool loop, every change that withdraws permission between rounds (offline, allowlist entry
  removed, local-network profile removed) results in 0 further requests reaching the stand-in server.
- **SC-002**: 100% of a table of at least 10 look-alike, wrong-port and wrong-case destinations gives the same verdict
  and code at tool time as MG-139/MG-170 give at set-up.
- **SC-003**: A redirect in any round ends the loop with 0 further rounds and 0 contacts to the redirect target.
- **SC-004**: All existing MG-139 and MG-170 networking tests pass unchanged with no live source.
- **SC-005**: With the MG-139 behaviour restored (live settings ignored), `backlog.r8_062.ac01` fails.

## Traceability

- AC-1 → User Stories 1-3, FR-001..FR-007, FR-011, FR-012, SC-001..SC-003, SC-005. Old route → FR-008, SC-004.
  Privacy → FR-009, FR-010.

## Dependencies and shared code

- Extends MG-139 (pass) and keeps MG-170's resolved-address checks and MG-1358's redirect judgement.
- Shares the guarded transport request and result with MG-2334 (consent and checked address for a non-loopback local
  provider). The two features touch the same transport files with separate fields and separate tests.
- Connection pinning to the resolved address is MG-3906, not this feature.

## Assumptions

- The live source reads the same per-user settings the Models panel writes; the person changes them through the existing
  panel or settings file. Showing "settings changed" in the studio window is a GUI split (studio window slot, new id).
- The person-started Claude connect check (MG-587) builds its own one-shot settings per action and keeps them.
- The studio CLI host that pins local-only mode for `studio critique s5a` keeps its fixed settings (no live source).
- A request already on the wire is not interrupted by a settings change; explicit cancel and consent revocation still
  cancel it as today.
