# Data Model: MG-4155

## Left-out entry (existing MergeLeftOut, new parts)

| part | reason | when |
|---|---|---|
| `lock:track:<number>` | `lock_not_merged` | the draft set or cleared the track's lock; the song did not change it |
| `lock:note:<number>` | same | a note |
| `lock:chord:<tick>` | same | a chord at that start |
| `lock:section:<bar>` | same | a section starting at that bar (from 0, as the merge's section keys) |
| any of the above | `both_changed` | the song changed the same flag to another value |

A new item that is locked in the draft is named with `lock_not_merged` and arrives unlocked.
Sorted with the other left-out entries by part (selective_merge.cpp:874).
