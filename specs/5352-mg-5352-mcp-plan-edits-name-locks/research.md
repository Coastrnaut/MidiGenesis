# Research: MG-5352

- Decision: use the list that `applyTransaction` makes (MG-1643). Rationale: it is what the command line prints; read in `src/mgl/transaction.cpp`: only writing bars again
  and tiling a theme again fill it, so harmony and arrangement edits never do.
  Alternatives considered: compare the made part with the result (a second rule for the same question).
- Decision: absent when empty. Rationale: same as the command line; recorded answers don't change.
  Alternatives considered: always a count, as for engine swaps (every recorded answer would change; nothing is gained, since an edit always looks).
- Decision: advice in the message, not a field. Rationale: a refused call has only text, and five places already share the form `<code>: <message>`.
  Alternatives considered: advice in brackets (the engine's message ends in a bracket already), so it follows after a semicolon.
- Decision: "Only the person can unlock it". Rationale: no tool changes a lock: the four plan operations
  (`TxOpKind` in `include/midigenesis/mgl/transaction.h`) have none for it, and in `src/mcp` only test probes set one.
  Alternatives considered: the engine's advice alone (it reads as if the assistant could unlock).
- Item 12 checked: `src/mcp/protocol/server.cpp` names the missing grant and `midigenesis_mcp --grant CAP`, or the flag of the other server. Nothing to do.
