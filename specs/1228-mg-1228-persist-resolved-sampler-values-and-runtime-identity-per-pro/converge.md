# Outside converge: MG-1228

- Date: 2026-12-24
- Commit: 8d6b3e0d23
- Batch: groups-1378-g1 (decision 446, dialogue A, A3; group-brief 5b)
- Reader: outside converge sub-reader (built none of this feature)
- Outcome: **converged**

Entry point: the studio window sets the log at start (src/gui/mainwindow.cpp:155-159, `provider-calls.jsonl` beside the
library) -> ProviderFactory::setCallIdentityLog (src/qt/provider_factory.cpp:251) -> every chain built for a studio AI
step pushes IdentityRecordingProvider directly around the adapter (provider_factory.cpp:393-395) ->
IdentityRecordingProvider::send writes before the inner send (src/ai/provider/call_identity.cpp:361-363).

| Item | (a) caller from a product entry point | (b) registered gate test (labels, result) | (c) promise text, checked? | Verdict |
|---|---|---|---|---|
| FR-001 record before every send, innermost layer | provider_factory.cpp:393-395 (layer order validation..call_identity..adapter) | test_provider_factory (tier_gate, Passed; layer list :524); ai.call_identity (ai;tier_gate, Passed) | n/a | met |
| FR-002 five sampler fields | identityResolverFor(o, ...) at :395 | ai.call_identity (Passed) | n/a | met |
| FR-003 runtime fields known/unavailable, server hash 64 hex | call_identity.cpp serverWeights | ai.call_identity (Passed) | "server hash is not a SHA-256" checked | met |
| FR-004 values at send time | resolve in send :361 | ai.call_identity (Passed) | n/a | met |
| FR-005 no prompt/credential/provider name | record schema | ai.call_identity; test_provider_factory (:561-579) (Passed) | n/a | met |
| FR-006 write failure -> no send, `identity.write_failed` names file | call_identity.cpp:246, :363 | test_provider_factory (:549), ai.call_identity (Passed) | message names the file and what to do; code checked | met |
| FR-013 largest call number refused | call_identity.cpp:290, :340 | ai.call_identity (Passed) | n/a | met |
| FR-014 provider name without user info | netpolicy.cpp:135 refuses; name sanitised | test_provider_factory (:561-579, Passed) | n/a | met |
| FR-007 append-only, damaged lines listed | CallIdentityLog::readAll | ai.call_identity (Passed) | n/a | met |
| FR-011 thread/process safe | CallIdentityLog lock | ai.call_identity (Passed) | n/a | met |
| FR-012 numbering continues, skips damaged | call_identity.cpp:290 | ai.call_identity (Passed) | n/a | met |
| FR-008 file weights hash = SHA-256 | weightsFromFile | ai.call_identity (Passed) | n/a | met |
| FR-009 Qt-free core, mocks only | src/ai in mg_core | governance.qt_free_core (gate) | n/a | met |
| FR-010 no file path in record | schema | ai.call_identity (Passed) | n/a | met |
| SC-001..SC-004 | as above | ai.call_identity, ai.call_identity_context_length, test_provider_factory (Passed) | | met |

Gaps: 0. Note: T011 is unticked, but ai.call_identity and test_provider_factory passed in join-r1-product.log at this
commit. Studio CLI role runs (mock/replay only) do not go through the factory and are out of FR-001's scope
("every studio entry point" of the window). tasks.md unchanged.
