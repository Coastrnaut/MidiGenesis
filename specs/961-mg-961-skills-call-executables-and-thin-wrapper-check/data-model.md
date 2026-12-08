# Data model: MG-961

- **Skill command line**: file, block index, old text, new text, placeholders (<evidence>, <bin>, <session>, <entry>,
  <name>, <fresh>).
- **O9 case**: command path (verb), exit code (0, 2, 3, 5, 7), planted input, old exit, old error code, new exit, new
  error code, stdout form (envelope schema id or empty), stderr form (non-empty or empty), match.
- **Logic site**: file, line, category (hash | zip | schema | journal | transcript | render | canonical_write | freeze).
- **Retained entry**: glob or `file#begin-marker..end-marker`, reason, end condition.
- **Key class row (condition 10)**: key, emitter (file:line), class, old default.
