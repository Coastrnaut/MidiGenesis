# Contract: what the person reads (MG-4354)

| Situation | Text (the numbers are examples) |
|---|---|
| request refused by the request limit | as today: "requests limit 1 (used 1 ...)" in the page's own sentence; code `budget.requests` |
| tokens, cost | as today: `budget.total_tokens`, `budget.cost` |
| output limit lowered below what a running song planned | "The output limit is now 4,096 tokens; this song was planned with 8,192. Nothing more was sent. What is finished is kept." code `consent.max_tokens` |
| *Apply*, stored | "Applied. Limits hold from the next request on, everything else from the next song." |
| *Apply*, context too small for a chosen output limit | "Not applied: the output limit you set (16,000 tokens) does not fit a context of 8,192 tokens. Lower the output limit or keep a larger context." |
| *Apply*, automatic output limit follows | "Applied. The output limit changed from 8,192 to 2,048 tokens, because the context is smaller now." |
| a model was connected and limits changed | one line per limit: "Requests per session: 3 before, 50 now." |
| table, present period | limit and what is left; below the table: "Each page counts for itself, and Claude and the local model apart. This table adds up everything of this window." |
| table, older period of the studio without limits | "not recorded" |
| table, no limit set | "no limit" |

Codes are not new. Every number is written with its unit. The two lines above the table and the message are read out by a screen reader as text.
