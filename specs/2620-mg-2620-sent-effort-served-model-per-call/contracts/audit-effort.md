# Contract: per-call effort in the audit record (MG-2620)

Audit record JSON (every record): `"effort_sent": "<value>" | null`, beside `model` (served), optional
`requested_model`, `selection`, `pinned_model`, `pin_held`.

| Case | model | requested_model | effort_sent |
|---|---|---|---|
| Claude, effort high, served = requested | served id | absent | "high" |
| no effort configured | served id | absent | null |
| local, thinking off | served id | absent | "off" |
| served != requested, effort medium | served id | requested id | "medium" |
| mock / replay | as before | as before | null |
