# Research: MG-1951
- Decision: reuse cacheHints. Rationale: one rule for every 2026-07-28 result. Alternative: per-method constants (rejected: drift).
- Decision: tools/list "private" only when a song workspace is bound (the ws host, grants shape the list via MG-1711).
  The general server's list is the same for every client of the binary, so "public".
- Decision: goldens via goldens_update.cmake CLASS=mcp (the named tool), never by hand.
