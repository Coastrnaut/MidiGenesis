# Converge: MG-4740, locks are checked before an AI request for a song change is sent

Copied from outside readings; no result of the recorder's own. Each reader built none of this feature and ran nothing.

| Reading | Who, when | Read at | Verdict |
|---|---|---|---|
| closeout/g10-compose/MG-4740.md | outside reader, 2026-12-27 | 047640570a (full copy) | NOT READY, 0 blocking in the code, 4 formal points |
| closeout/judge-g10-join.md, part 4 | outside reader, 2026-12-27 | the gate 10 join | reading confirmed again |
| closeout/judge-faults-34a.md | outside reader, 2026-12-27 | 69ac74aed6 | 5-4740-verb-last-check is red, but not with the expected text: not proven. Boxes that may be ticked listed in its part 3; outcome box **not met** |

judge-compose-repairs.md has no point for this id. The builder's own paper on the repairs is closeout/g10-compose/repairs-1227.md (not an outside reading); it names 12 patches `N-4740-*.patch`, checked with `git apply --check` at 8e50e6f706, not run then.

## Converge table (closeout/g10-compose/MG-4740.md, at 047640570a)

| FR | Code | Test | Verdict |
|---|---|---|---|
| 001 checked before it is offered | sentence_song.cpp `startRun`, `refuseBefore`; verbs.cpp `buildVerbRequest`; contextual_actions.cpp preview | ac01, ac02, ac03; Global change only in ai_verbs_check | met |
| 002 the commit's own rule | lock_send_check.cpp asks `checkLockRule` with trial changes; no rule of its own | lock_send_check: 300 random songs, a refused request may not have an answer that the rule takes | met |
| 003 no record, or "not sent" | sentence_song `NotSent`; llm_song_plan.cpp:992, :1067; api_verb_route before the reservation | ac01 (0 sent records), ac05 (no open send) | met |
| 004 names the lock, not the person's reason; "Nothing was sent" only when true | lock_send_check.cpp:174-188; brief_editor.cpp:1003, :1018 | wholeSong, partOfTheSong; ac05 reads the window's whole text | met |
| 005 the brief like Write | `prepareAiBrief` goes the same way | ac01 | met |
| 006 again at the moment of sending, after each wait | the five `lastCheck` places | ac05, ac06, ac07; rate limit: run_send_gate_check `lastCheck`; turn: lastCheckAfterTheTurn | met |
| 007 a free part goes out, same bytes | verbs.cpp, contextual_actions.cpp | ac02 compares the bytes for Section edit, ai_verbs_check for Create; for Vary only the count | met, proof for Vary thin |
| 008 Ask is never refused | verbs.cpp:584 | ac02 | met |
| 009 a paid reply is kept | llm_song_plan.cpp:1067-1077 | ac04, ac05 | met |
| 010 table of routes | contract; MG-4883 and MG-4357 exist, and MG-4883's ledger note now covers local models too | - | met |
| 011 sends and stores nothing | lock_send_check.cpp | - | met |

Reader: ac01 to ac08 and core.lock_send_check passed in the builder's final log. The tests press the real buttons and count requests at a stand-in, so they can go red.

Money and lost work (same reading): no open gap in the routes this feature covers. Known gap outside it, named by the contract: Generate > Compose still sends without asking the locks (MG-4883, pending). The song is kept there, so the money is not lost, only the place.

## Later readings
- judge-faults-34a.md, part 1: 5-4740-verb-last-check is red, but not with the expected text, so it doesn't count.
- judge-faults-34a.md, part 3: money-and-locks.md CHK001-022 and the other 15 items of requirements.md (from the reading above); T001-T018, T020 and T022 (reading above and gate 10, MG-1807 run 20261227T200616Z at 69ac74aed6); T021 (gate 10 guards; lists commit 2413bde4df and 69ac74aed6).

## What stayed open
- T019: "take out each check, see its test red": 5-4740 isn't proven (judge-faults-34a.md).
- T023: its first half is met by gate 10; it also asks for "rounds 6 and 7 of the plants", and no list says which faults these are. Name the faults in the line; 5-4740 is probably one.
- Outcome box (requirements.md): SC-004 as T019; SC-002 asks for the request byte for byte as before for Section edit and for Vary; for Vary only the count is compared (test_mg4443 :567).
- The owner's yes for the texts listed at the end of closeout/g10-compose/MG-4740.md.
- Smaller points of the first reading: contract wording 6 (ai_song_flow.cpp:433) has no test and doesn't say where the paid beginning of the plan is (MG-4325 to settle); the data model should say that changes of instrument are not tried by the check.
- The ticks come after the gated commit 69ac74aed6, so the record waits for a later gate.
