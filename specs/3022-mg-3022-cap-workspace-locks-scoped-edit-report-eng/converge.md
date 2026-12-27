# Outside converge: MG-3022

- date 2026-12-24
- commit 8d6b3e0d23
- batch groups-1378-g7 (outside converge, decision 446 A3, 5b)
- outcome gaps (6)

The feature adds reporting variants of the scoped acceptance (acceptScopedProposalReported and ScopedEditReport,
include/midigenesis/workspace/scoped_accept.h, src/workspace/scoped_accept.cpp). grep over src/: no caller outside
scoped_accept.cpp. The existing acceptScopedProposal keeps its callers (src/workspace/stale_proposal.cpp:212, :268) and
results (FR-004). FR-005 itself names the develop-idea panel of the studio window as a split for the window slot; no CLI
command or MCP tool returns the report. So the report is not reached by any person or agent.
Gate tests (join-r1-product.log, tier_gate, Passed): backlog.mg_3022.ac01_intended_and_actual,
ac01_prior_score_kept_on_refusal, ac01_planted_report_rejected (tests/core_standalone/scoped_edit_report_check.cpp,
tests/regen_scope.cmake); unchanged: core.regen_scope_standalone, core.regen_scope_oracle.

| Item | (a) caller from entry point | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 report with intended and actual changed notes | not reached (acceptScopedProposalReported: no product caller) | backlog.mg_3022.ac01_intended_and_actual; Passed | report text() | yes (not reached) |
| FR-002 actual measured from stored heads; empty on refusal | not reached | ac01_intended_and_actual, ac01_prior_score_kept_on_refusal; Passed | n/a | yes (not reached) |
| FR-003 refusal code/message, outside notes, before/after head and hash, prior score kept | not reached | ac01_prior_score_kept_on_refusal; Passed | refusal message passed through | yes (not reached) |
| FR-004 commit path and its rules unchanged | existing callers stale_proposal.cpp:212, :268 | core.regen_scope_standalone, core.regen_scope_oracle; Passed | n/a | no |
| FR-005 available to every caller; the window panel shows it | not reached (no caller uses the variants; the panel is a split) | none through an entry point | n/a | yes (missing) |
| SC-001 committed edit: intended = actual = stored difference | not reached | ac01_intended_and_actual; Passed | n/a | yes (not reached) |
| SC-002 three refusals, empty actual, head unchanged 3 of 3 | not reached | ac01_prior_score_kept_on_refusal; Passed | n/a | yes (not reached) |
| SC-003 planted false reports rejected 2 of 2 | test only (oracle) | ac01_planted_report_rejected; Passed | n/a | no |

## Gaps
FR-001, FR-002, FR-003, FR-005, SC-001, SC-002 (6): the report exists only as a core call proven by core tests. Task T012 appended.
