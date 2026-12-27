# Data model: MG-2788

No new stored data. The check reads:

| Record | Field read | Rule checked |
|--------|-----------|--------------|
| Attempt (request journal) | count per session, state, dispatched mark | unchanged by resume |
| Pending decision | attempt id, outcome, choices | each unresolved single request still listed, outcome kept, choices retry/abandon |
| Counting sender | calls | 0 during pause and resume |
| Song branch | head revision | unchanged by pause and resume |

Snapshot = (sender calls, attempts of the session, dispatched attempts, pending decision ids with outcomes). Resume passes when
the snapshot after equals the snapshot before.
