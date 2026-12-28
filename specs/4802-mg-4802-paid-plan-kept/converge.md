# Converge: MG-4802, a paid plan of Compose is kept before it is used

Copied from outside readings; no result of the recorder's own. Each reader built none of this feature and ran nothing.

| Reading | Who, when | Read at | Verdict |
|---|---|---|---|
| closeout/g10-compose/MG-4802.md | outside reader, 2026-12-27 | 047640570a (full copy) | NOT READY, 0 blocking in the code, 4 formal points |
| closeout/judge-compose-repairs.md | outside reader, 2026-12-27 | 7fda87e47a | "a deleted plan is really gone": settled (`deletedPlanIsGone`); still lacking: planted faults, logs named in the papers, the owner's yes |
| closeout/judge-g10-join.md, part 4 | outside reader, 2026-12-27 | the gate 10 join | readings confirmed again; T018 by 507c36f017 and the guides |
| closeout/judge-faults-34a.md | outside reader, 2026-12-27 | 69ac74aed6 | boxes that may be ticked listed in its part 3; for 4802 faults 2-denied and 3-closing caught |

The builder's own paper on the repairs is closeout/g10-compose/repairs-1227.md (not an outside reading).

## Converge table (closeout/g10-compose/MG-4802.md, at 047640570a)

| FR | Code | Verdict |
|---|---|---|
| 001 on disk before it is checked | structured.cpp:369 calls `received` directly after the send; mainwindow.cpp hands `ctx.received` to the plan; `keepNewCallFile` writes a new file only, never over another | met |
| 002 no place, no question, no send | mainwindow.cpp:2419 `canKeepPlans` before consent | met |
| 003 not stored: no second request | structured.cpp:369 `mayAskAgain` | met |
| 004, 005 told now and at the next start | `tellKeptPlans`, notifications.cpp:201 | met |
| 006 to 008 read it, make the song, 0 requests, "used" only when the song is in place | kept_plans.cpp, `composeFromKeptPlan`, `plansUsed` only in `placeComposedSong` | met |
| 009 checks and repair as before | test_structured.cpp | met |
| 010 denied answer never written | only `text` is written, `refusedText` stays in the window | met |
| 011, 012 folder, menu | `compose-plans` beside the library; :1197 | met |
| 013 closing asks | mainwindow.cpp:3826 | met |

Reader: the 13 named tests and the whole program (test_mg4802_paid_plan_kept) passed in the builder's final log, through the real window.

Money and lost work (same reading): nothing found for Claude. A kill after the answer leaves the file; a kill between "song in place" and the rename gives one notice too many, never a lost plan. Stated limit: an answer that is no JSON, or one that a safety check refused, is only in the window; closing asks first.

## Later readings
- judge-compose-repairs.md: deleting a kept plan now has a test; T001 still needed its line on the merge distance (it is in the T001 line since).
- judge-faults-34a.md, part 3: kept-plan.md was already ticked (the first reader agreed with each item); T001 (the distance is in the line); T018; T020 (faults 1, 2, 2-used, 3-job at 7fda87e47a; 2-denied and 3-closing at 69ac74aed6); outcome box met (SC-001 to 003 by gate 10, MG-1807 run 20261227T200616Z at 69ac74aed6; SC-004 by the faults). Nothing stays open there.

## What stayed open
- The owner said yes to keeping the answers as plain text (12-27 13:42, folder compose-plans and its guide row). The owner's yes for its other texts (listed at the end of closeout/g10-compose/MG-4802.md) is missing.
- Smaller point of the first reading: the list of kept plans shows only date and time, not the model (MG-4969, B2).
- The ticks come after the gated commit 69ac74aed6, so the record waits for a later gate.
