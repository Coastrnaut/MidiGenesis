# Contract: naming and advice

This contract owns the rule for usage limits. MG-4725 follows it.

## Order of endings in the stream reader

1. Output that can't be read (malformed), then the void rules
2. API key
3. Another model (`cli.model_swap`)
4. An answer with a good result line: an answer, whatever rate-limit event came before it
5. **Usage limit** (below)
6. The other error results, in today's order: safety stop, execution error, throttle, login, overload, connection, unknown
7. No result line: not known (`cli.uncertain`, `cli.network`; MG-4725's words)

The turn and budget limits of the program itself (`cli.max_turns`, `cli.max_budget`) come before 5, as today.

## When a usage limit is named

Only what follows the last model output counts.

| Result line | Names the limit |
|---|---|
| error | the words of the result line or of Claude Code's own message (MG-4047), or a rejected event; not when the words name the length limit of one answer |
| none | Claude Code's own message, or a rejected event that doesn't report extra usage |

A sign that model output follows names nothing. Without a result line, the message of ending 7 then adds: "; the weekly usage limit was named before the last answer".

When the factory ended the program at a continuation, a limit in the cell's record of the stream replaces `cli.continued`. A cancel, Offline or a time limit stays
what it is.

## The advice

In this order: the reset sentence, or the credit sentence; for a model limit the other models; what came; the cost of sending again; the sentence on the other
songs, only when some were never sent. Words: spec.md, "Visible wording". No sentence names a rerun command.

## Old records

An old record gets the note and the advice only when all hold: its code is one of the five of FR-008; it is no answer in use (state `replied` or `delivered`); its
stream can be read; today's reader, with the arm of run.json, gives a usage limit for it.
