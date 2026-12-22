# Research: MG-2369

## D1. Which side changes
- Decision: the command line. Rationale: the MCP output schema requires `path`, `line`, `column`; MCP goldens and
  clients rely on it. Alternative: relax MCP (rejected: changes a published contract and the interop goldens).

## D2. Scope of the writer change
- Decision: a validate-only writer; compile (`validation`) and decompile keep the old writer.
  Rationale: FR-003; those outputs have their own consumers and no MCP twin of the same shape.

## D3. How the check compares
- Decision: parse both, compare `dump()` of the parsed objects (compact, key-ordered by the JSON library).
- The MCP side runs in process through `builtinRegistry().call("mgl.validate", ...)`, the same handler the server uses.
- Sources the transport refuses (empty, over 256 KiB) and invalid UTF-8 are skipped by name, as MG-831 does.

## D4. Planted faults
- AC-1: the CLI object with `path` removed from each empty-path diagnostic (the MG-201-era shape) must mismatch.
- AC-2: a pager that starts each page at `next_offset - 1` (repeats) and one at `next_offset + 1` (skips) must be caught.
