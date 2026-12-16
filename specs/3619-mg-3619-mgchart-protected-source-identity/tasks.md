# MG-3619 tasks

- [ ] T001 Check overlap with MG-1102 and record the result as a ledger note.
- [ ] T002 [US1] Add the identity block to the write request in src/mgl/chart_writer.cpp and compute it during validation; refuse requests missing fields.
- [ ] T003 [US1] Recompute and compare the identity block from disk right before writing; refuse with the differing field; `core.chart_identity`.
- [ ] T004 [US1] Refuse overlapping spans, stale occurrences, same-count substitutions, adjacent-lane moves and out-of-occurrence return changes; fixtures in `core.chart_identity`.
- [ ] T005 [US2] Emit source receipts with parent and identity; comment-only and blank-line revisions in `cli.chart_write_identity`.
- [ ] T006 [P] Pass the block through the CLI and MCP (`mcp.chart_write_identity`); update docs/cli/README.md and docs/mcp/README.md; keep `cli.chart_write` and `cli.chart_midi_analysis` green.
