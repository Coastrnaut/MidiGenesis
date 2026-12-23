# What each AI route really sends

Group R77. Plan committed 2026-12-23, 04:50 EST, before the results. By reading only: no MidiGenesis program is run and no provider is asked.

## Plan

- Product: `main` at `c5a5429958`. Guides: the same commit, and the local branch `fix/docs-against-program` at `829b11cde3`.
- Question: the privacy page says that a request holds "only the notes of the selected tracks in the selected bars" and that private tracks stay out. Is this true for each route?
- Method: find every place that calls a model connection (send, generate, tool loop, Claude Code process), and go back from there to the window, command or MCP call that starts it. Then read the function that builds the text.
- For each route: entry point, builder, content, what later turns or tools add, whether the exact text is shown first, how often consent is asked, and whether a limit on tracks or bars has any effect.
- What would prove the earlier finding wrong: a call of `buildScopedContext` or `buildBarDiffRequest` from any route, or a control that sets a private mark.
- Then: each sentence of the two guides that is wrong or missing, with a replacement; and the limiting code that no route calls.
- Words used: **read** = seen in the code; **by name** = found by a search for the name only; **inferred** = concluded, not seen.
