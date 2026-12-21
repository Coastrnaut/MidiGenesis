# Research: MG-3779

- **Decision**: reuse `shell::requestRepair` for the copy. **Rationale**: the lock and scope rule already exists and is
  tested; the audition must hear exactly what a repair would make. **Alternatives**: applying the preview directly (would
  bypass locks).
- **Decision**: reuse `AbAuditionController` (load, setSideLabels, setStartBar, setLoopRegion). **Rationale**: the ledger
  says "uses the existing A/B audition"; one transport, switch keeps position, stale handling. **Alternatives**: a new player.
- **Decision**: the plan step is Qt-free in mg_core shell. **Rationale**: bar arithmetic and refusal order are testable
  without Qt and reusable by a later CLI or MCP path.
- **Decision**: the panel is not docked by this feature. **Rationale**: the A/B panel itself is not docked (MG-500);
  docking is a layout change with its own tests.
