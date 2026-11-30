# Tasks: MG-170 Endpoint policy

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/endpoint-policy.md, quickstart.md
**Tests**: required (constitution §V): tests written and seen failing before the policy changes.

## Phase 1: Setup

- [X] T001 Create `.autonomy/evidence/MG-170/` for the red-phase log and gate evidence

## Phase 2: Foundational tests (red first)

- [X] T002 Write `tests/qt/test_endpoint_policy.cpp`: (a) data-driven surprise table of at least 18 rows: decimal/hex/octal/short IPv4 and padded IPv6 -> `net.noncanonical_address`; mapped IPv6 (local and remote) refused; hex private literal remote refused; IDN look-alike of api.anthropic.com -> `net.not_allowlisted`; percent-encoded host refused; LAN without profile -> `net.local_only` / `net.private_address`; userinfo -> `net.userinfo`; compatible host over HTTP -> `net.scheme`; canonical loopback/IPv6 loopback, official API and compatible HTTPS host accepted (FR-001..FR-003, SC-001); (b) local profiles: exact host+port allowed with `net.ok_local_profile` in local-only and approved-remote; other port/host refused; integer spelling refused; metadata and public hosts never approvable; offline still refuses (FR-004); (c) persistence of `network/localProfiles` and invalid stored profiles -> offline (FR-004); (d) `checkResolvedAddresses` table: public ok, any private/loopback/link-local/mapped -> `net.resolved_private`, empty -> `net.dns_failed`, loopback name must resolve only to loopback, literal needs no resolution (FR-005); (e) `guardedPostJson` with an injected resolver answering 127.0.0.1 for an allowlisted name -> refused, `transportFailure` policy_refused, zero connections; literal hosts never resolved (FR-005, SC-002); (f) `providerTlsConfiguration()` is VerifyPeer + TlsV1_2OrLater; HTTPS to a plain local listener fails with no body (FR-006); (g) source scan of `src/` for `ignoreSslErrors`, `VerifyNone`, `QueryPeer`, `AutoVerifyPeer` (SC-003); (h) MG-139 spot checks unchanged (FR-008, SC-004)
- [X] T003 Build Debug and record the failing output to `.autonomy/evidence/MG-170/red-phase-build.log`

## Phase 3: User Story 1 - No address trickery (P1) MVP

- [X] T004 [US1] In `include/midigenesis/qt/netpolicy.h` / `src/qt/netpolicy.cpp`: compare raw host text with the normalised literal (`net.noncanonical_address`), refuse IPv4-mapped IPv6 (`net.mapped_address`), compare names in ACE form, refuse percent-encoded names; keep every MG-139 code (FR-001, FR-002, FR-008)

## Phase 4: User Story 2 - Only approved destinations and transport (P1)

- [X] T005 [US2] In `include/midigenesis/qt/llm.h` / `src/qt/llm.cpp`: `providerTlsConfiguration()` (VerifyPeer, TlsV1_2OrLater) applied to HTTPS requests in `guardedPostJson`; redirects unchanged (FR-003, FR-006, FR-007)

## Phase 5: User Story 4 - Names cannot be rebound (P1)

- [X] T006 [US4] Add `HostResolver`, `systemHostResolver()`, `isNonPublicAddress()`, `checkResolvedAddresses()` to netpolicy; add `GuardedHttpRequest::resolver` and resolve-then-check for host names in `guardedPostJson` before any network object (FR-005)

## Phase 6: User Story 3 - Approved local profile (P2)

- [X] T007 [US3] Add `LocalProfile` ("applies only to 10/8, 172.16/12, 192.168/16, fc00::/7 literals; exact host and port") and `NetworkSettings::localProfiles`; evaluate before the local-only refusal; persist as `network/localProfiles` JSON; invalid -> Offline/empty (FR-004)

## Phase 7: Polish

- [X] T008 Flip T07's "DNS resolution and SSRF checks on the resolved address" mitigation in `docs/security/threat-register.json` to implemented citing `test_endpoint_policy` slots and noting the residual re-resolution window; regenerate `docs/security/threat-model.md`; add the justified surface-allowlist entry for the `QSslSocket` enum use in `src/qt/llm.cpp`; threat check clean (FR-009)
- [X] T009 Docs: endpoint policy paragraph in `docs/security.md`
- [X] T010 Run `test_endpoint_policy`, `test_netpolicy`, `test_llm_client`, `test_provider_local`, `test_claude_messages`, `test_credentials`, `test_studio` until green
- [X] T011 Commit `feat(mg-170): ...`; native gates (Debug, Release, core) on the clean tree; record evidence

## Dependencies

T001 -> T002 -> T003 (red) -> T004 -> T005 -> T006 -> T007 -> T008 -> T009 -> T010 -> T011.

## Parallel example

T008 and T009 touch different files after T007.

## Implementation Strategy

MVP = US1 (refuse surprising spellings). US2 and US4 complete the P1 safety scope; US3 adds the
opt-in LAN profile.
