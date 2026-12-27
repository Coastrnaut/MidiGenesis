# Outside converge: MG-4072

- Date: 2026-12-24
- Commit: 8d6b3e0d23
- Batch: groups-1378-g3 (decision 446, dialogue A, A3; group-brief 5b)
- Reader: outside converge sub-reader (built none of this group)
- Outcome: **converged**

Tests: names and labels from ctest-8d6b-names.tsv; results from join-r1-product.log (product guards, slot-5 at 8d6b3e0d23).

Entry point: every studio provider request to a local-compatible server (Models > Network mode Local only, an approved LAN
server; AI verbs, compose, provider check) goes through the one transport in src/qt/llm.cpp: policy at send time (:382),
plain-HTTP GET over a socket that never uses a proxy (:247, :390), every other request on QNetworkAccessManager :395 with
`if (requestGoesDirect(out.decision)) nam.setProxy(QNetworkProxy::NoProxy)` :399; requestGoesDirect in
src/qt/netpolicy.cpp:185-187; resolved-address check isNonPublicLiteral :51-81.

| Item | (a) Product caller | (b) Gate test, labels, result | (c) Promise text checked |
|---|---|---|---|
| FR-001 LAN server direct, all methods | llm.cpp:399 (net.ok_local_profile), :247/:390 | test_local_compatible (tier_gate) Passed (lanServerNeverUsesAProxy). Corrected 2026-12-25: at this commit the case asked only requestGoesDirect for the LAN server, no transport call; the transport check and its log are task T012 | - |
| FR-002 loopback direct, remote keeps proxy settings | netpolicy.cpp:185-187 (net.ok_allowlisted not direct) | same, Passed (remote control case) | - |
| FR-003 new non-public ranges | netpolicy.cpp:70 (fec0::/10), :80 (198.18/15), :81 (240/4, 255.255.255.255), 0/8 and 192.0.0/24 beside them | test_endpoint_policy (tier_gate) Passed (reservedRangesAreRefused) | codes net.resolved_private / net.private_address checked |
| FR-004 NAT64/6to4 judged by carried IPv4 | netpolicy.cpp:51-60 | same, Passed (public embedded rows pass) | - |
| FR-005 exact code per refused spelling | test table | test_endpoint_policy Passed | - |
| FR-006 net.dns_failed through the transport | llm.cpp resolver path | test_endpoint_policy Passed (dnsFailedThroughTransport, network-object count unchanged) | - |
| FR-007 pinning untouched | only the proxy line changed in the transport (:399) | test_netpolicy (tier_gate) Passed | - |
| FR-008 no outbound in tests | test-only | the three programs Passed | - |
| SC-001..SC-003 | as above | Passed | - |
| SC-004 planted faults | process evidence (plan.md Results, T010) | - | - |

Egress/privacy: this closes a path where the song prompt and token could go to a system proxy; the product transport now
sends approved LAN requests direct and refuses the reserved ranges before any connection. Open task T011 ("converge
with a table") is answered by this file. No gap.
