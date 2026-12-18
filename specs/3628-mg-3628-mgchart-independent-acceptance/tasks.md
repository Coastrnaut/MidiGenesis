# MG-3628 tasks

- [x] T001 Define the verdict record (strict verdict, causes, both gains, identity report, sound decision with receipt hashes) and the five separate title states in the Qt-free core (src/core).
- [x] T002 [US1] Implement `midigenesis chart accept` in src/cli reading only the recorded contract and files from disk; `core.chart_accept` covers thresholds, ties, exact 1e-9 gains, lost metric and hash mismatch.
- [x] T003 [US2] Reprove the final source and credited MIDI against both the step and the trusted original (10A) and count at most one ID; corrections recorded separately.
- [x] T004 [US1] Apply the MG-3607 identity checks; `cli.chart_accept_negatives` covers nonmusical controls, a moved hook onset and a 16 ms nudge.
- [x] T005 [US3] Add the stage-4 sound decision through the MG-3627 guard and MG-3608 receipts; no receipt gives pending; a cell without a receipt is in `cli.chart_accept_negatives`.
- [x] T006 [P] Reprove the archived 146 evidence in `cli.chart_accept_archive146`; expose the command as an MCP tool with `mcp.chart_accept`; update docs/cli/README.md and docs/mcp/README.md.

Amended 2026-12-16 (owner decisions 109, 128 and 130-136; plan amended): T001-T006 are delivered by
`scripts/experiments/review/accept.py` (separate `python -I` process) instead of a C++ `chart accept` command.

- [x] T007 Implement accept.py: contract file, hash checks, suggest and analyze --all on every pair, verdicts per FR-13, two records (parent and O) per FR-2, identity per FR-3, term sets per FR-9, bytes per FR-10, scope per FR-11, receipts per FR-12, sound decision pending without host evidence.
- [x] T008 `cli.chart_accept` fixture test; reproduce 146-s002, 073-s002, 060-s003 and 154-s006 privately (hashes and verdicts only).

Tick review 2026-12-18 (amendments/007.md): T001, T005 and T006 are met through accept.py and `cli.chart_accept` as
rescoped there. T002 (exact boundary fixture), T003 (correction record, MG-3632) and T004 (waits on T010, owner Q2)
stay open.

Tick review 2026-12-18 (amendments/008.md): T002 (boundary fixtures) and T003 (MG-3632 correction record) are met
and ticked. T004 stays open with T010, waiting on owner Q2.

Tick review 2026-12-18 (amendments/009.md): owner Q2 chose report-only for the hook and timing checks. T004 is met
(nonmusical controls refused; a moved hook onset and a 16 ms nudge reported, never a cause, in `cli.chart_accept`;
MG-3607's own check in `core.chart_identity`) and ticked; T010 is closed by the owner's choice.
