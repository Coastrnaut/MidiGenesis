# Contract

1. `stopOnCtrlC()` may be called more than once; it sets the handler once and always gives the same flag. The flag never goes back.
2. The first Ctrl+C (Windows also Ctrl+Break; elsewhere SIGINT) sets the flag. The next one is answered by the system.
3. `evolve` with a set flag returns "cancelled" after at most one more song. The caller must not use `best` as a result then.
4. `campaign` ends with 130 only when its stop reason is "cancelled". The sentence goes to standard error, the summary line to standard output as before.
5. `readPlanJson(text, limits)` skips a byte order mark, refuses in this order: size (`mgl.schema.too_large`), depth (`mgl.schema.too_deep`), values (`mgl.schema.too_many_elements`), anything else that isn't JSON (`mgl.schema.json_parse`). It never upgrades and never writes.
6. `mgl.lint`: a note or warning of the loading is a finding with the same code, severity, path, message and hint, after lint's own findings and within the list's bound. `warnings` counts the loading's warnings too; `errors` and `ok` don't change by them.
