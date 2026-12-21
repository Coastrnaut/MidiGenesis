# Data model

| Record | Fields | Rule |
|--------|--------|------|
| window use | role, track, first bar, last bar, touched (track, bar) list, whole-track changes | touched inside, no whole-track change except the engine of the own track, whose record outside the window stays; at least one touched |
| decision | proposal id, expected word in the reason, decision, reason, waiting | invalid, the word is in the reason, not waiting |
| session run | calls per role, tokens left before each request, tokens asked per request | calls at or under the limit, asked at or under left |
| stop | status, starts after the stop, calls, waiting proposals | cancelled, 0, 1, 0 |
