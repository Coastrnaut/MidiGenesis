# Outside converge: MG-2497

date 2026-12-24
commit fc642405e1
batch batch-00
outcome gaps (10)

Not built at fc642405e1: no `keySourceText`, `describeKeySource`, `keyChangeBar` or `pianoroll_key_source_check` exists
in src/, include/ or tests/ of the copy, and no test `backlog.r8_224.ac01` is registered (ctest-fc64-names.tsv). All
tasks T001-T010 in tasks.md are open (`[ ]`); they already list the remaining work, so no Convergence phase was added.

| Item | (a) caller from entry point (file:line chain) | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 bottom-left key-source line | missing: guideLayer (src/pianoroll/guides.cpp) draws no source line | none (backlog.r8_224.ac01 not registered) | "the song's key" / "from the key change at bar N": absent | yes (missing) |
| FR-002 same rule as scale guide, 1-based bar | missing | none | none | yes (missing) |
| FR-003 label style, words not colour | missing | none | none | yes (missing) |
| FR-004 spoken guide text sentence | missing: LayeredRollWidget::guideText (src/gui/pianoroll_raster.cpp) unchanged | none (test_layered_roll_guides; tier_gate; Passed covers MG-425 only) | "Key <label>, the song's key.": absent | yes (missing) |
| FR-005 guide off: identical drawing | today's behaviour holds trivially (nothing added); no test of this feature pins it | core.pianoroll_guides; tier_gate; Passed (MG-425 baseline only) | none | yes (no test of this feature) |
| FR-006 song unchanged | n/a (nothing built) | none | none | no |
| FR-007 test fails on MG-425 and planted source | missing (no test) | none | none | yes (missing) |
| SC-001 1,000 random songs | missing | none | none | yes (missing) |
| SC-002 0 drawing differences, guide off | missing (no test) | none | none | yes (missing) |
| SC-003 spoken text names same source | missing | none | none | yes (missing) |
| SC-004 planted faults fail | missing | none | none | yes (missing) |

## Gaps

- The whole feature is unbuilt on the gated commit: T001-T010 open. Run /speckit-implement on the existing tasks, then
  register backlog.r8_224.ac01 (tier_gate) and re-converge.
