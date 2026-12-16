# MG-3628 tasks

- [ ] T001 Define the verdict record (strict verdict, causes, both gains, identity report, sound decision with receipt hashes) and the five separate title states in the Qt-free core (src/core).
- [ ] T002 [US1] Implement `midigenesis chart accept` in src/cli reading only the recorded contract and files from disk; `core.chart_accept` covers thresholds, ties, exact 1e-9 gains, lost metric and hash mismatch.
- [ ] T003 [US2] Reprove the final source and credited MIDI against both the step and the trusted original (10A) and count at most one ID; corrections recorded separately.
- [ ] T004 [US1] Apply the MG-3607 identity checks; `cli.chart_accept_negatives` covers nonmusical controls, a moved hook onset and a 16 ms nudge.
- [ ] T005 [US3] Add the stage-4 sound decision through the MG-3627 guard and MG-3608 receipts; no receipt gives pending; a cell without a receipt is in `cli.chart_accept_negatives`.
- [ ] T006 [P] Reprove the archived 146 evidence in `cli.chart_accept_archive146`; expose the command as an MCP tool with `mcp.chart_accept`; update docs/cli/README.md and docs/mcp/README.md.
