# Contract: `specialists` of an AI song

A list of four entries, always in this order: `harmony_specialist`, `percussion_specialist`, `counterpoint_specialist`,
`expression_specialist`.

| Field | Meaning |
|---|---|
| `role` | the id of the role |
| `run` | true when the session started the role (amendment 001); it may have proposed nothing |
| `reason` | only when `run` is false |

Reasons:

| Case | Text |
|---|---|
| not in the session, harmony | the chords come from the plan; the music theorist may propose changes |
| not in the session, percussion | the drum part comes from the plan; the rhythm specialist may propose changes |
| not in the session, counterpoint | second voices come from the plan; no role checks or writes them |
| not in the session, expression | loudness, timing and note lengths come from the plan; no role shapes them |
| skipped | the session had no steps left |
| the session was cancelled or failed before the role's turn | the session ended before its turn |
| `studio song create` | this command makes the song from the plan and runs no role |

The studio's message: "Not run for this song: harmony specialist (the chords come from the plan; ...), ...". It is empty when all
four ran. The two commands have no `specialists` before the step generate. The details of these roles in the role list have the line "AI song: not run; <reason>".
