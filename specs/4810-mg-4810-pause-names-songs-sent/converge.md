# Converge: MG-4810, a factory pause names the songs already sent

Copied from outside readings; no result of the recorder's own. Each reader built none of this feature and ran nothing.

| Reading | Who, when | Read at | Verdict |
|---|---|---|---|
| closeout/g10-compose/MG-4810.md | outside reader, 2026-12-27 | 047640570a (full copy) | NOT READY, 0 blocking in the code, 4 formal points |
| closeout/judge-g10-join.md, part 4 | outside reader, 2026-12-27 | the gate 10 join | reading confirmed again |
| closeout/judge-faults-34a.md | outside reader, 2026-12-27 | 69ac74aed6 | all four faults of 4810 caught (1, 2, 3 at 7fda87e47a in judge-faults-36.md; 4-4810-number-at-the-halt at 69ac74aed6); boxes that may be ticked listed in its part 3 |

judge-compose-repairs.md has no point for this id. The builder's own paper on the repairs is closeout/g10-compose/repairs-1227.md (not an outside reading); it notes MG-4810's test was fitted after it met a line of MG-4848.

## Converge table (closeout/g10-compose/MG-4810.md, at 047640570a)

| FR | Code | Test | Verdict |
|---|---|---|---|
| 001 the sentence at a halt between songs | factory_run.cpp:652 `withSongsSent`; :1953 after the last song has ended; :1989 and :2077 in the wait for the reset | limit, no room, wait ran out | met |
| 002 N counts requests that left, after the last song has ended | :1438 up, :1850 down when it did not leave | eight songs at once, one refused before it left: "7 were sent before" | met |
| 003 across several batches in turn | factory_interleave.cpp:291, :315, :334-336 | interleave case | met |
| 004 none sent: today's words | `songs <= 0` | two cases, one after an earlier start | met |
| 005 message and stored state agree | the state is written from the same result, factory_run.cpp near the end of `runFactory` | the stored file is read | met |
| 006 sending, codes and exits stay | no change there | exit codes are compared | met |

Reader: `backlog.mg_4810.pause_names_songs_sent` and `core.factory_reset_wait` passed in the builder's final log. The test runs the real program with a stand-in for Claude Code, so it can go red.

Money and lost work (same reading): no gap. Only words change; what is sent and booked is untouched.

## Later readings
- judge-faults-34a.md, part 3: messages.md CHK001-014 and the other 15 items of requirements.md (from the reading above); T001-T009 and T011 (reading above and gate 10; T009 names gate 10's run as its log); T010, all four faults; outcome box met (SC-001, 002 by gate 10, MG-1807 run 20261227T200616Z at 69ac74aed6; SC-003 by the faults). Nothing stays open there.

## What stayed open
- The owner's yes for factory_run.cpp:655 "no further song was sent; 1 was sent before" and "no further song was sent; N were sent before", in the place of "nothing was sent".
- Smaller point of the first reading: quickstart.md doesn't name the eight-songs case of `core.factory_reset_wait`.
- The ticks come after the gated commit 69ac74aed6, so the record waits for a later gate.
