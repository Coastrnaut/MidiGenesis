# Data model: MG-1168

- **PublicDeclaration**: file, line, kind (function, class, struct, enum, alias, constant, variable, macro use), name,
  comment text or none, verdict (`commented`, `history-only`, `uncommented`, `pinned`).
- **CommandEntry**: tool, command, description (one line, non-empty).
- **Baseline**: `count N`, N never raised.
- Report line: `<file>:<line>: <verdict>: <kind> <name>` or `<tool> <command>: no description`.
