# Contract: `midigenesis mgl validate` output for the two refusals

Text: `PLAN:L:C: error mgl.lex.non_ascii: non-ASCII character '♯' (U+266F) outside a string or comment` then
`  hint: write the sharp as '#', as in F#4` (exit 4, a parse refusal).
JSON: the diagnostic's "code", "line", "column" unchanged; "hint" carries the new text.

Text: `error mgl.motif.too_deep: motif references nest deeper than 64 levels: phrase 'P70' reaches phrase 'P5'` (exit 5);
hint unchanged. MCP `mgl.validate` returns the same diagnostic (shared check).
