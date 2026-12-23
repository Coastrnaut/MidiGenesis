# Research: MG-4141

- Decision: the rule lives in the writer behind new edit entry points. Rationale: MCP and CLI share it (AC-3), and the
  receipt, size and identity checks then see the written text (AC-1, AC-2). Alternatives: patch the receipt in the CLI
  (leaves MCP and the false refusals); change `writeChart` itself (would change chart-replace and nollm bytes when a
  section's notes are equal, against the byte rule).
- Decision: detect the no-op from rows before building the TAKE line. Rationale: equal sorted rows are exactly empty
  `added` and `removed`; deciding before the line is built skips the overlap refusal on rows that are not written.
- Decision: move `registerOverlaps` into mg_core unchanged. Rationale: it uses only the chart compiler; MCP needs it.
- Decision: no MCP schema change. Rationale: output schemas are open; schema text feeds generated catalogues.
- Decision: near-limit chart built in the test from funk-002 plus comment lines. Rationale: no new fixture; comment
  bytes count toward the limit and a rewritten TAKE line adds about 1-2 kB.
