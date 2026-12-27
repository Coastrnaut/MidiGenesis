# Converge: MG-4784, Cancel says when a request had already been sent

Copied from outside readings; no result of the recorder's own. Each reader built none of this feature and ran nothing.

| Reading | Who, when | Read at | Verdict |
|---|---|---|---|
| closeout/g10-compose/MG-4784.md | outside reader, 2026-12-27 | 047640570a (full copy) | NOT READY, 0 blocking in the code, 4 formal points |
| closeout/judge-compose-repairs.md | outside reader, 2026-12-27 | 7fda87e47a | contracts/texts.md: settled, agrees with 4805. Still lacking: planted faults, logs named in the papers, the owner's yes |
| closeout/judge-g10-join.md, part 4 | outside reader, 2026-12-27 | the gate 10 join | readings confirmed again |
| closeout/judge-faults-34a.md | outside reader, 2026-12-27 | 69ac74aed6 | all five faults of 4784 caught (3-close at 7fda87e47a in judge-faults-36.md; four at 69ac74aed6); boxes that may be ticked listed in its part 3 |

The builder's own paper on the repairs is closeout/g10-compose/repairs-1227.md (not an outside reading).

## Converge table (closeout/g10-compose/MG-4784.md, at 047640570a)

| FR | Code | Test | Verdict |
|---|---|---|---|
| 001 the sentence after a Cancel, when a request had left | verbs.h:107-108 (one place); ai_verb_panel.cpp:758; sentence_song.cpp:147, brief_editor.cpp:1001; ai_song_flow.cpp:367 | verb_page, sentence_window, plan_request | met |
| 002 else word for word as before | the same places | each test compares the whole text both ways | met |
| 003 the connection says it, not the button | api_verb_route.cpp:1329-1330; cli_verb_transport.cpp:127 (program started); ai_song_flow.cpp:326 | verb_page: words and booking are compared | met |
| 004 the rest of the text stays | the same | the same | met |
| 005 stored, and said when the send is closed | `request_left` in sentence_song.cpp:121 and chart_repair.cpp:427; brief_editor.cpp:972-982 | sentence_window opens the song again before it closes the send | met |
| 006 booking and codes stay | no change there | api_verb_route tests | met |

Reader: the three tests passed in the builder's final log and can go red.

Money and lost work (same reading): no gap. The words follow the same fact as the booking: "may be charged" is said exactly when the reservation stays.

## Later readings
- judge-compose-repairs.md: contracts/texts.md follows MG-4805 and agrees with it.
- judge-faults-34a.md, part 3: messages.md CHK001-014 and the other 15 items of requirements.md (from the readings above); T001-T012 (readings above and gate 10); T013, all five faults; outcome box met (SC-001, 002 by gate 10, MG-1807 run 20261227T200616Z at 69ac74aed6; SC-003 by the faults). Nothing stays open there.

## What stayed open
- The owner's yes for the sentences verbs.h:107-108, sentence_song.cpp:147 and brief_editor.cpp:981-982 (listed at the end of closeout/g10-compose/MG-4784.md). The ledger calls them a reversible lead decision; the first reader found no answer.
- Smaller points the first reader put outside this id: the contextual actions don't name the charge (needs an id if wanted); after a Cancel of the plan flow "Show refused plan" isn't offered (MG-4749/MG-4441). The third point (sentence window) was repaired under MG-4805.
- The ticks come after the gated commit 69ac74aed6, so the record waits for a later gate.
