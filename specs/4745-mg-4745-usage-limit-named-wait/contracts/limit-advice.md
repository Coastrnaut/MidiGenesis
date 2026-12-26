# Contract: naming and advice

Order in the stream reader: void rules, API key, other model, **usage limit**, other error results, no result line.

A usage limit is found when Claude Code's own message or the error result names one (MG-4047's words), or a rate-limit event has the status `rejected` and the
error isn't the length limit of one answer.

The advice, in this order: the reset sentence; what came; the cost of sending again; the sentence on the other songs, only when some are left. Words: spec.md,
"Visible wording".

An old record gets the note only when all hold: code `cli.model_swap` or `cli.error_result`; the stream can be read; it names a usage limit; no model other
than the expected one is in it.
