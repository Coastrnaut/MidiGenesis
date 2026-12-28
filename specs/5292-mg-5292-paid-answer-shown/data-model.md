# Data model: MG-5292

Nothing is stored. Both entries live in memory.

## Unstored answer

| Field | Session tab | Compose with AI tab |
|---|---|---|
| text | one answer: its text; more: each under a line with its role's title | the parts of this plan question that no store holds, joined in order |
| whose | the titles of the roles | empty |
| paid | the run's model can cost money (`ai::mayCharge`) | the same for the plan request's model |
| name for the file | `session-<run id>` | `plan-<attempt id>` |

## States

| State | How it begins | How it ends |
|---|---|---|
| none | start of the program; next request begins; Delete | an answer can't be stored |
| shown | the run or the plan question ended; judged once, then | saved; deleted; the next request begins after the question; the studio closes after the question |
| saved | the person's Save wrote all of it | the file is changed or gone (counts as shown again); as above, without a question |

## What a run notes about an answer that the song didn't record

`role`, `reply` (a request had gone out), `text` (may be empty), `mock`, `used` (the run got the answer all the same), `changes` (ids of the
changes that a model made from this answer). Shown when `text` isn't empty, and not when one of `changes` is in the run's list as a staged change.
Decided once, when the run's thread ends.

## What the plan service holds

`unstoredText` of the plan question: every reply is added when it arrives. Emptied by a stored result, and by a recorded repair that holds the
whole reply. Parts of one cut-off answer follow each other directly; two answers have an empty line between them.
