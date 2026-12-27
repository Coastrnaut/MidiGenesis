# Research: MG-3351

- Decision: two programs, one per library (mg_core workspace, mg_mcp tools). Rationale: mg_core tests must not link
  mg_mcp; the existing lock tests are split the same way. Alternative: one mg_mcp program covering both (rejected: the
  core preset would lose the workspace proof).
- Decision: planted faults mutate the test's expectation, not product code. Rationale: the ask is test-only (FR-005);
  a test switch in the lock check would be a product change. Alternative: a host test switch (rejected for that reason).
- Decision: volume is controller 7 (core/score.h ControlEvent ControlChange a=7). Rationale: Track has no volume field.
- Decision: "nothing stored" is head revision id + version count + SHA-256 of the head version's serialized song, the
  in-memory store having no file. Rationale: the same three facts locked_bars_workspace_check uses.
