# Tasks: Redirect targets and relay hosts are judged by the allowlist (MG-1358)

**Input**: Design documents from `specs/1358-mg-1358-privacy-provider-piano-roll-system-guard/`
**Tests**: requested (acceptance test `backlog.cap_0072.ac01_enforce_host_allowlist_redirect`, planted failure).

## Phase 1: Setup

- [X] T001 Confirm the relay list API (`mg::ai::auditHosts`, include/midigenesis/ai/connection_status.h) is linked into mg_qtsupport and returns a warning naming the service for relay hosts only (no edits to src/ai/provider/connection_status.cpp)

## Phase 2: Foundational

- [X] T002 Add `QString redirectTarget;` and `std::optional<EndpointDecision> redirectDecision;` to `GuardedHttpResult` in include/midigenesis/qt/llm.h ("filled only for 3xx answers; the target is never resolved through DNS or contacted")

## Phase 3: User Story 2 - No relay endpoint is allowed (P1)

**Independent test**: evaluateEndpoint refuses relay spellings in every mode; look-alikes stay allowlist-judged.

- [X] T003 [US2] In src/qt/netpolicy.cpp `evaluateEndpoint`, after the URL validity, scheme, offline and user-info checks and before loopback/profile/allowlist rules, refuse hosts flagged by `mg::ai::auditHosts` with code `net.relay_endpoint` and a reason naming the relay service

## Phase 4: User Story 1 - A redirect elsewhere is refused and named (P1)

**Independent test**: a fake provider on 127.0.0.1 answers 301/302/307/308; the second fake server gets no connection.

- [X] T004 [US1] In src/qt/llm.cpp `guardedPostJson` (POST and plain GET paths), on a 3xx answer resolve `Location` against the request URL (`QUrl::resolved`), store the host in `redirectTarget` and `evaluateEndpoint(target, request.network)` in `redirectDecision`; never connect to it
- [X] T005 [US1] In src/qt/llm.cpp `transportFailure`, make the `net.redirect` message `HTTP <status> redirect to <host> refused (<decision code>); redirects are never followed`, omitting the target part when there is none, with no credentials or body
- [X] T006 [US1] Create tests/qt/test_redirect_allowlist.cpp: MockHttpServer on 127.0.0.1 in ApprovedRemote mode with an allowlist; 301/302/307/308 to a non-allowlisted host give `net.redirect` naming the host and `net.not_allowlisted`; a relay target gives `net.relay_endpoint`; an allowlisted target is still refused; relative and invalid targets judged; second server 0 connections; one request only. US2 cases: relay host second in the allowlist, case, trailing dot and subdomain spellings refused; `notngrok.io` not relay
- [X] T007 [US1] Register `backlog.cap_0072.ac01_enforce_host_allowlist_redirect` (`mg_qt_tests test_redirect_allowlist`, offscreen env, TIMEOUT 300) in tests/qt/CMakeLists.txt

## Phase 5: Polish

- [X] T008 Build mg_qt_tests through the build token and run `backlog\.cap_0072\.|^test_redirect_allowlist$|^test_netpolicy$|^test_cloud_regression$|^test_llm_client$`; planted failure (leave the redirect target unjudged) fails the check, then restore

## Dependencies

T001 → T002 → T003 → T004 → T005 → T006 → T007 → T008. US2 (policy) before US1 (relay decision used for redirect targets).

## Parallel opportunities

T006 can be written alongside T003-T005 (different file).

## Implementation strategy

MVP = US2 + US1 together (one acceptance test); finish with T008.
