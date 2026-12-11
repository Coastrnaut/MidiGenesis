# Data model: RP-207

| Entity | Fields | Rules |
|---|---|---|
| Lane section | lane, protocol and sha, label, b134 table, allowed/forbidden sentences, status, placeholder count | status open → filled only after the lead's ENDED reference |
| Process fact | field, value, lead citation (message time EST or path:line) | only from the lead; "unknown (lead: reason)" when not given |
| P1 field | name, definition, source type | fixed by the research lead's commit; citations carry that sha |

State: section `open` (shell) → `facts received` → `filled` (0 placeholders) → `reviewed` (label, billed/booked, no
pooled numbers re-checked).
