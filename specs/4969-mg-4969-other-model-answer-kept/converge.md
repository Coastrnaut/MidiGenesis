# Converge: MG-4969, a paid answer of another model is kept

Copied from outside readings; no result of the recorder's own. Each reader built none of this feature and ran nothing.

| Reading | Who, when | Read at | Verdict |
|---|---|---|---|
| closeout/g10-compose/MG-4969.md | outside reader, 2026-12-27 | 047640570a | NOT READY, 2 blocking (B1 money: FR-008 held only for the AI verb route; B2: Compose didn't name the models) |
| closeout/judge-compose-repairs.md | outside reader, 2026-12-27 | 7fda87e47a | NOT READY, one blocking point: B1 repaired for the session, the song and the batch, not everywhere (verb route, limit per key, paid address of another provider). B2 repaired |
| closeout/judge-g10-last-part.md | outside reader, 2026-12-27 | 2f3f2e57b8 against a604e00315 | money: the blocker on MG-4969 is repaired (api_verb_route.cpp, test costOfAnAnswerNotUsedCase red before, green after) |
| closeout/judge-faults-36.md | outside reader, 2026-12-27 | 7fda87e47a | faults 1, 2, 3, 5-compose and 6 of 4969 caught; T001-T014 and T016 met; answers.md CHK004 read again, met |
| closeout/judge-faults-34a.md | outside reader, 2026-12-27 | 69ac74aed6 | faults 4, 5 and 7 of 4969 caught; boxes that may be ticked listed in its part 3; outcome box **not met** |

The builder's own paper on the repairs is closeout/g10-compose/repairs-1227.md (not an outside reading), with rulings 452, 454 and 455.

## Requirement table (closeout/g10-compose/MG-4969.md, at 047640570a)

| FR | Code | Test, able to go red |
|---|---|---|
| 001 | met, audit.cpp:560-575 | r6_pin_model_check; fault 1 |
| 002 | not met for Compose (B2; repaired later, see below) | test_served_model_text; mg_4806 case |
| 003 | met, contextual_actions.cpp:824, 893-902 | other_model_notes_kept, _window_kept; fault 3 |
| 004 | met | other_model_plan_kept, _compose_kept; faults 4, 5 |
| 005 | met | session: other_model_session_listed. Verb panel and brief editor: only the route is tested, no window case |
| 006 | met | the same tests |
| 007 | met | r6_pin_model_check; second refusal keeps nothing |
| 008 | not met outside the verb route (B1; repaired later, see below) | core.api_verb_route; faults 2, 5, 7 |
| 009 | met, keepRefusedAnswer gets notes, code and our sentence | not looked at directly |
| 010 | met by reading | no direct test |

## Later readings
- judge-compose-repairs.md: session limit, song limit and batch now keep the worst case booked for an answer of a model without a price or without a name, and the record says "cost unknown"; a dated name is priced as the asked model unless it has a price of its own. Three ways were still left that counted too little: the AI verb route, the limit per key and a paid address of another provider. B2: Compose's note names both models; SC-004 and the guide say "Kept AI plans" shows only date and time.
- repairs-1227.md (builder) answers those three ways under rulings 454 and 455; judge-g10-last-part.md reads the verb route as right and the blocker as repaired.
- judge-faults-34a.md, part 3: answers.md CHK001-020 and the other 15 items of requirements.md; T001-T014 and T016 (readings above and gate 10, MG-1807 run 20261227T200616Z at 69ac74aed6); T015, all eight patches. Outcome box not met.

## What stayed open
- Outcome box (requirements.md): SC-001 counts five ways, one of them "verb panel or brief editor"; no window test there has the answer of another model (judge-faults-34a.md).
- No planted fault exists for rulings 452, 454 and 455 in the session, a key's limit and a batch; no task asks for one (judge-faults-34a.md part 4).
- The owner's yes for the texts (contracts/texts.md; listed at the end of closeout/g10-compose/MG-4969.md and in repairs-1227.md).
- Not covered, named in the spec: MG-5239 and MG-5240. judge-g10-last-part.md names for MG-5240 a billing or rate-limit error in the middle of a stream that books 0.
- Smaller points of judge-compose-repairs.md: `billedModel` fallback when the dated name's own price lacks the cache price (repaired by the shared helper per repairs-1227.md); batch record "cost unknown" while `cost.known` stays true, only without a cost limit.
- The ticks come after the gated commit 69ac74aed6, so the record waits for a later gate.
