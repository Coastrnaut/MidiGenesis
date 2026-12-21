# Research: MG-3779

- **Decision**: reuse `shell::requestRepair` for the copy. **Rationale**: the lock and scope rule already exists and is
  tested; the audition must hear exactly what a repair would make. **Alternatives**: applying the preview directly (would
  bypass locks).
- **Decision**: reuse `AbAuditionController` (load, setSideLabels, setStartBar, setLoopRegion). **Rationale**: the ledger
  says "uses the existing A/B audition"; one transport, switch keeps position, stale handling. **Alternatives**: a new player.
- **Decision**: the plan step is Qt-free in mg_core shell. **Rationale**: bar arithmetic and refusal order are testable
  without Qt and reusable by a later CLI or MCP path.
- **Decision (2026-12-21, replaces "not docked")**: a tab of its own in the Roles dock with a menu action; see plan.md, amendment. **Rationale**: the agent
  findings tab exists only with a session on a workspace, while repairable findings come from a MIDI import. **Alternatives**: inside the agent findings tab (often absent), the compare
  page (its pair would be replaced).
