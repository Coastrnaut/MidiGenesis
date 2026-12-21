# Data model

| Item | Fields | Rules |
|---|---|---|
| Window place | section (from 0), track, first and last bar (from 1) | from the window's own request |
| Repair line | the MG-3820 line; the window's place when the entry's is incomplete | sorted as the shared text, not cut |
| Repair turn | as before, plus `issue_lines` | `issue_lines` only with the option on |
| Result, `fsd` block | `repair_turn_location` ("yes" or "no"), `repair_turn_text_sha256` | the first only when the option is given, the second only with yes |
| Resume settings | the same two | the same rules; a difference refuses the resume |
