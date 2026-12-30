# Research: MG-5352

- Decision: use the list that `applyTransaction` makes (MG-1643). Rationale: it is what the command line prints; read in `src/mgl/transaction.cpp`: only writing bars again
  and tiling a theme again fill it, so harmony and arrangement edits never do.
- Decision: absent when empty. Rationale: same as the command line; recorded answers don't change.
- Decision: advice in the message, not a field. Rationale: a refused call has only text, and five places already share the form `<code>: <message>`.
- Decision: "Only the person can unlock it". Rationale: no tool changes locks (docs/guides/ai-composer.md).
- Item 12 checked: `src/mcp/protocol/server.cpp` names the missing grant and `midigenesis_mcp --grant CAP`, or the flag of the other server. Nothing to do.
