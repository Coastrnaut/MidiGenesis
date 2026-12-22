# CLI contract: MG-1717

`midigenesis mgl fix-preview PLAN ...`, `midigenesis mgl spec SPEC --plan PLAN ...`, `midigenesis mgl fuzz PLAN...`:
when a text PLAN fails to lex, standard error holds `PLAN: <line>:<col>: error mgl.lex.<name>: ...` lines (the same
format as validate) and the exit code is 4. Nothing else changes.
