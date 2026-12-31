# Converge (first look, the builder's own): MG-1619

2026-12-31, branch feat/night-group-3 at f618e7ba0f. By reading only: nothing was built or run on this branch.

"Filter" is `backlog.cap_0225.ac01_take_filter_finds_sustained_changes`, "index" is `core.workspace_history_search_standalone`. All code is in
src/workspace/history_search.cpp.

| Item | Where | Test | State |
|---|---|---|---|
| FR-001 | `sectionsOverlapping`, called for each changed note on both sides | filter (a pad from bar 6 into the chorus; the control that ends at bar 8) | written, not run |
| FR-002 | `changedSpans` over the tempo lists, with `sectionsStartingIn` | filter (tempo change in the chorus) | written, not run |
| FR-003 | `changedSpans` over the key changes; `sectionsStartingIn` up to the first key change for the opening key | filter (key change, opening key) | written, not run |
| FR-004 | `sectionsAt` is now `sectionsOverlapping` of one tick | filter (a note that starts in the chorus), index (existing check) | written, not run |
| FR-005 | no writer and no stored field in the diff | read in the diff | holds by reading |

Expected on the test commit (f2bb8cb835; it compiles from a6a88a469d on): the filter misses the sustained note, the tempo change, the key change and
the opening key. The code is f976fa670d. SC-002 needs the run of the index check. The faults of SC-003 are not run (decision 484).

Open: every box, for a reader or a log (T008 first), and an outside converge. Gaps found: none, so no task was added.
