# Data model: MG-3386

## Cell state (read from the run folder, never stored)

| Field | Values for this feature |
|------|------|
| `state` | adds `incomplete` (a `replied` or `held` last attempt whose reply file is absent, unreadable or changed) |
| `code` | `factory.reply_missing` \| `factory.reply_differs` |
| `cls` | `incomplete` |
| `nextAction` | names `factory rerun --cell N` |

Order of rules per cell: no attempt → pending; record missing → sending → uncertain (or live, MG-3772); recovery file
(MG-3675); then the reply check of this feature on `replied` and `held`.
