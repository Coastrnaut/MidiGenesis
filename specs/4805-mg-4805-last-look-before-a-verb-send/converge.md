# Converge: MG-4805, one last look directly before a paid AI verb

Copied from outside readings; no result of the recorder's own. Each reader built none of this feature and ran nothing.

| Reading | Who, when | Read at | Verdict |
|---|---|---|---|
| closeout/g10-compose/MG-4805.md | outside reader, 2026-12-27 | 047640570a (full copy) | NOT READY, 0 blocking in the code, 5 formal points |
| closeout/judge-compose-repairs.md | outside reader, 2026-12-27 | 7fda87e47a | six faults and the row settings_changed_during_look: settled; a Stop in the sentence window before anything left is "not sent": right. Still lacking: planted faults, logs named in the papers, the owner's yes |
| closeout/judge-g10-join.md, part 4 | outside reader, 2026-12-27 | the gate 10 join | readings confirmed again |
| closeout/judge-faults-34a.md | outside reader, 2026-12-27 | 69ac74aed6 | all six faults of 4805 caught (five at 7fda87e47a in judge-faults-36.md, 1-4805-no-last-look at 69ac74aed6); boxes that may be ticked listed in its part 3 |

The builder's own paper on the repairs is closeout/g10-compose/repairs-1227.md (not an outside reading).

## Converge table (closeout/g10-compose/MG-4805.md, at 047640570a)

| FR | Code | Test | Verdict |
|---|---|---|---|
| 001 look after every question and wait | ai_verb_panel.cpp:693-706; api_verb_transport.cpp:174; api_verb_route.cpp `refusedAtLast` before the reservation, and again inside the connection; cli_studio_route.cpp:976 | look_after_the_wait, song_changed_behind_consent, song_changed_behind_preview | met |
| 002 Stop up to the start of Claude Code | cli_studio_route.cpp:867-873, `stopped()` after the look and directly before the counter | stop_during_program_check, stop_at_the_last_look, settings_changed_during_look | met |
| 003 a Cancel survives the route's reset | the panel's own mark `stopAsked_`; brief_editor.cpp:733 `stopNow_` | cancel_before_api_send, cancel_in_the_sentence_window | met |
| 004 not counted, booked or resent | api_verb_route.cpp:1329 `nothingLeft`, `SettleOutcome::NotSent`; the counter is written after the look | cancel_during_the_wait, window_closed_during_look (journal says not_sent, no open call) | met for the verbs; the sentence window was a smaller point, repaired later (see below) |
| 005 the page says why | ai_verb_panel.cpp `notSent` | the texts are compared | met |
| 006 a Stop counts for its own send only | `forgetStop`, a new mark per send | both Stop tests send again: one request | met |
| 007 no second list of reasons | the lock question of MG-4740 is asked first, then the song and the Cancel | lock_set_behind_consent, edits_not_stored | met |
| 008 same bytes | the look isn't part of the text | Claude Code compares the hash of the text sent | met |

Reader: the 12 tests passed in the builder's final log. They go through the panel, count at a stand-in, read the cost record from disk, and read the settings as the next start would. They can go red.

Money and lost work (same reading): no gap found. A Cancel during the wait gives the reservation back only when the connection itself says that nothing left; every other end stays "may be charged".

## Later readings
- judge-compose-repairs.md: the papers now count six faults with the row settings_changed_during_look. In the sentence window a Stop before anything left is "not sent", not counted, nothing to close; an answer that arrived, or a request that left, is never called "not sent" (brief_editor.cpp:763).
- judge-faults-34a.md, part 3: last-look.md CHK001-013 and the other 15 items of requirements.md (from the readings above); T001-T010, T012-T014 (readings above and gate 10); T011, all six faults; outcome box met (SC-001, 002 by gate 10, MG-1807 run 20261227T200616Z at 69ac74aed6; SC-003 by the faults). Nothing stays open there.

## What stayed open
- The owner's yes for the new sentence cli_studio_route.cpp:871 "you stopped it before Claude Code started; nothing was sent" and for the sentence-window wording of the repairs.
- Merge note that stays (first reading): this look comes before MG-4858's `recordStart()`. judge-faults-34a.md small point: `stopBeforeSend` in `confirmSend` has no fault of its own.
- The ticks come after the gated commit 69ac74aed6, so the record waits for a later gate.
