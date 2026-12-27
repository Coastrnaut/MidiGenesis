# Outside converge: MG-2440

date 2026-12-24
commit 8d6b3e0d23
batch groups-1378-g7 (outside converge, decision 446 A3, 5b). Re-read on 8d6b3e0d23: no caller of interveningChange, reapplyPreview or reapplyGesture outside src/workspace/stale_reapply.cpp and tests (grep over src/); results from join-r1-product.log. The open finding is task T011 (Phase 8), not appended again.
outcome gaps (5)

| Item | (a) caller from entry point (file:line chain) | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 intervening change | not reached: interveningChange (src/workspace/stale_reapply.cpp:11) is called only by reapplyPreview (stale_reapply.cpp:42) and tests/core_standalone/gesture_reapply_check.cpp:61; no caller in src/gui, src/cli, src/mcp | backlog.r8_167.ac01; tier_gate; Passed (truncated case at gesture_reapply_check.cpp:233) | `ws.reapply.base` "the version the change started from is not part of branch ..." (stale_reapply.cpp:33); code checked at test:189, text not | yes (not reached) |
| FR-002 reapply stored once | not reached: reapplyGesture (stale_reapply.cpp:67) -> bridge.edit(..., "reapply: "+label) (:79); only caller tests | backlog.r8_167.ac01; tier_gate; Passed | label "reapply: <label>" checked (test:123) | yes (not reached) |
| FR-003 clashes refused, preview | not reached: reapplyPreview (stale_reapply.cpp:40) -> mergeEnvelopes (:52) -> `ws.reapply.conflicts` (:54, :77); only caller tests | backlog.r8_167.ac01; tier_gate; Passed | "the change clashes with what changed in between: <kind:identity (reason)>" (:77); code checked (test:143, :159), item text not asserted beyond code | yes (not reached) |
| FR-004 no check bypassed | not reached (as FR-002); store goes through DocumentBridge::edit, the bridge's normal path | backlog.r8_167.ac01; tier_gate; Passed (read-only test:182, noop test:170) | `ws.bridge.noop` "the change is already part of the current version" (:61); code checked | yes (not reached) |
| FR-005 nothing existing changes | n/a (no behaviour change); evidence: stale_reapply.h:8 "nothing here runs unless a caller asks"; no document_bridge file touched | core.workspace_document_bridge_standalone; tier_gate; Passed | none | no |
| FR-006 discarded redo reachable | existing path: studio actionUndo (src/gui/mainwindow.cpp:511) -> StudioDocument::undo (src/gui/document.cpp:813) -> stepHistory (document.cpp:757) on the DocumentBridge; the guarantee is a test pin | backlog.r8_167.ac02; tier_gate; Passed | "backlog.r8_167.ac02: OK (...)" (test:303) | no |
| FR-007 planted faults | n/a (test only); gesture_reapply_check.cpp:287-294 (ac01 planted MG-327 stand-in), :274-276 (ac02) | backlog.r8_167.ac01, backlog.r8_167.ac02; tier_gate; Passed (FAIL_REGULAR_EXPRESSION tests/workspace_bridges.cmake:159-160) | OK lines checked by PASS_REGULAR_EXPRESSION | no |
| FR-008 Qt-free core | n/a (constraint); src/workspace/stale_reapply.cpp in mg_core, no Qt include | governance.qt_free_core; tier_fast,tier_gate; Passed; build.qt_free_core_guard; Passed | none | no |
| SC-001 AC-1 counts | not reached from a product entry point (as FR-001..004) | backlog.r8_167.ac01; tier_gate; Passed | as above | yes (not reached) |
| SC-002 AC-2 byte-identical, 0 defects | test only (verifyGraph test:257) | backlog.r8_167.ac02; tier_gate; Passed | none | no |
| SC-003 tests fail on planted fault | test only (as FR-007) | backlog.r8_167.ac01/ac02; tier_gate; Passed | none | no |
| SC-004 diff touches no bridge/studio/golden file | n/a (process); new files only: include/midigenesis/workspace/stale_reapply.h, src/workspace/stale_reapply.cpp, tests/core_standalone/gesture_reapply_check.cpp, tests/workspace_bridges.cmake:153-161 | none needed | none | no |

## Gaps

- FR-001, FR-002, FR-003, FR-004, SC-001: the core functions have no product caller; the studio notice with Reapply is
  the split named in spec Scope, never bound. Appended T011 (Phase 8: Convergence) in tasks.md.
- Note: the intervening list's messages are checked by code only, not by message text.
