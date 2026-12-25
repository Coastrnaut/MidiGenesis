# Outside converge: MG-3359

- date 2026-12-24
- commit 8d6b3e0d23
- batch groups-1378-g7 (outside converge, decision 446 A3, 5b)
- outcome gaps (9)

The feature is the Qt-free combined acceptance: orch::previewCombined / orch::acceptCombined
(include/midigenesis/orchestration/selective_acceptance.h, src/orchestration/selective_acceptance.cpp) and
DocumentBridge::acceptCombined (include/midigenesis/workspace/document_bridge.h, src/workspace/document_bridge.cpp).
grep over src/: no caller outside those two files. The studio window's controls are the split MG-3359-gui (spec.md:78);
there is no CLI command or MCP tool. So no person can combine parts today; every combined behaviour is "not reached".
The single-part acceptance (MG-508) keeps its existing product path, unchanged.
Gate tests (join-r1-product.log, tier_gate, Passed): backlog.mg_3359.ac01_verse_and_chorus_together
(tests/core_standalone/combined_acceptance_check.cpp, tests/candidate_decisions.cmake) and core.selective_acceptance_standalone.

| Item | (a) caller from entry point | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 preview up to 8 parts | not reached | backlog.mg_3359.ac01_verse_and_chorus_together; tier_gate; Passed | n/a | yes (not reached) |
| FR-002 result = parts in order; overlap listed and blocking | not reached | same; Passed | overlap problem naming parts, bars, tracks | yes (not reached) |
| FR-003 one version + one decision only when hashes match; text over 2000 bytes refused | not reached | same; Passed | n/a | yes (not reached) |
| FR-004 candidates unchanged, not merge parents | not reached | same; Passed | n/a | yes (not reached) |
| FR-005 every MG-508 refusal applies | not reached | same (stale, locked, wrong hash); Passed | n/a | yes (not reached) |
| FR-006 one part = MG-508 result; stored decisions replay | single-part path unchanged (existing selective acceptance callers) | backlog.mg_3359.ac01 (one-part hash equals MG-508's); core.selective_acceptance_standalone; Passed | n/a | no |
| FR-007 undo restores the exact previous version | not reached | backlog.mg_3359.ac01; Passed | n/a | yes (not reached) |
| SC-001 verse of A + chorus of B, 1 version, 1 decision | not reached | backlog.mg_3359.ac01; Passed | n/a | yes (not reached) |
| SC-002 four refusals, 0 writes | not reached | backlog.mg_3359.ac01; Passed | n/a | yes (not reached) |
| SC-003 one-part preview equals MG-508 hash; undo; MG-508 tests pass | partly: MG-508 path reached, combined undo not | backlog.mg_3359.ac01, core.selective_acceptance_standalone; Passed | n/a | counted with FR-007 |

## Gaps
FR-001..FR-005, FR-007, SC-001, SC-002 and the combined half of SC-003 (9): proven in a core test only; the window or a
command that offers it is MG-3359-gui. Task T010 appended.
