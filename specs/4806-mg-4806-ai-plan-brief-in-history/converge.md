# Converge: MG-4806, a brief sent to the AI is in the prompt history

Copied from outside readings; no result of the recorder's own. Each reader built none of this feature and ran nothing.

| Reading | Who, when | Read at | Verdict |
|---|---|---|---|
| closeout/g10-compose/MG-4806.md | outside reader, 2026-12-27 | 047640570a (full copy) | NOT READY, 0 blocking in the code, 4 formal points |
| closeout/judge-g10-join.md, part 4 | outside reader, 2026-12-27 | the gate 10 join | reading confirmed again |
| closeout/judge-faults-34a.md | outside reader, 2026-12-27 | 69ac74aed6 | fault 1-4806-draft-only caught (both tests red); boxes that may be ticked listed in its part 3 |

judge-compose-repairs.md has no point for this id. The builder's own paper on the repairs is closeout/g10-compose/repairs-1227.md (not an outside reading).

## Converge table (closeout/g10-compose/MG-4806.md, at 047640570a)

| FR | Code | Test | Verdict |
|---|---|---|---|
| 001 recorded before the AI is asked | ai_song_flow.cpp:279 `saveForDispatchAndRecord`; both buttons go through `askForPlan` | the stand-in finds one entry at the moment it is asked | met; "Ask for a new plan" has no case of its own |
| 002 not recorded: nothing is sent, with the reason | ai_song_flow.cpp:280-283; prompt_history.cpp:139-147 | 5000 entries: 0 requests, the text, the draft is saved | met |
| 003 shown without opening the song again | prompt_history_panel.cpp, read again when shown | the tab was opened empty before | met |
| 004 search, reuse, delete | no change there | all three are pressed | met |
| 005 deleted entries don't count | prompt_history.cpp:58 | one delete, then 1 request leaves | met |
| 006 the request stays the same | only the record is added; the canonical text is used as before | the entry is compared, the request's bytes are not | met by reading |

Reader: both tests passed in the builder's final log and press the real buttons, so they can go red.

Money and lost work (same reading): no gap. When the record fails, nothing is sent. The person's words are saved as a draft.

## Later readings
- judge-faults-34a.md, part 3: record.md CHK001-010 and the other 15 items of requirements.md (from the reading above); T001-T009 (reading above and gate 10; T009 names gate 10's run as its log); T010 by the fault 1-4806-draft-only; outcome box met (SC-001, 002 by gate 10, MG-1807 run 20261227T200616Z at 69ac74aed6; SC-003 by the fault, both tests red). Nothing stays open there.

## What stayed open
- The owner's yes for ai_song_flow.cpp:282 "Nothing was asked: %1" and prompt_history.cpp:145 "The brief is saved as a draft, but it could not be listed in the history: " with its reason.
- Smaller point of the first reading: "Ask for a new plan" has no test case of its own.
- The ticks come after the gated commit 69ac74aed6, so the record waits for a later gate.
