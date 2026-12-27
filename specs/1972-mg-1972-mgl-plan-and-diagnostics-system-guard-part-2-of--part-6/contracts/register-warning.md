# Contract: mgl.sem.register_engine_fit (MG-1972)

- Code `mgl.sem.register_engine_fit`, name "register cannot host engine", severity warning, path `/tracks/<i>/register`.
- One per (track, engine) whose engine refuses the written REGISTER; pitched tracks with REGISTER only.
- Message names track, engine, written range and span, needed span with example range, and the fitting engine or
  "no built-in engine of role <role> works in <range>".
- Never refuses a plan; compile output unchanged. Lint `lint.register.engine_minimum` keeps code and severity, same fit text.
- Test: `mgl.register_warning`.
