# Data model

Nothing is stored. State of one bar while the program runs:

| Name | Meaning |
|---|---|
| notice | the bar's current message; empty: none |
| room for the notice | 0 without a notice; else its text width plus Qt's margins (8 px), at most half of the bar's content width |
| time is up | false when a notice appears or changes; true ten seconds later |
| step-aside rank of a field | none (default): never; otherwise lower ranks first: backup 0 (none after a failed backup), free space 1 (none when low), transport 2 |
| aside | the field has the width 0 now |
| short text of the AI button | "AI"; the full text while one or more approvals wait |

**Fit key** (MG-5287 data-model.md) also holds: the notice, "time is up", each field's step-aside rank and which field has the focus.

States of a field: full → short → aside. From aside back to what the rule gives without it: notice ended, time is up, or focus.
