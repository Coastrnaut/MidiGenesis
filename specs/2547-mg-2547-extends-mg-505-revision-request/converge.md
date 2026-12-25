# Outside converge: MG-2547
Date: 2026-12-24. Commit: 8d6b3e0d23 (gate 3's commit). Batch: conv-r batch-03 (outside reader, owner decision 450; decision 446, dialogue A, A1-A3).
Readers: outside reader of conv-r batch-03 (verdicts-03.tsv, outcome-03.tsv); box judge D (judge-D-verdicts.tsv).
Outcome: converged
Skill result: converged
This replaces the outside converge.md of commit b8abd2beeb, which read its results from join-r1-product.log; that version stays in Git history.

Gate: gate 3, run 20261224T145510Z (.autonomy/evidence/MG-1807/20261224T145510Z/test-product.log). Test lines confirmed Passed there:
backlog.r8_274.ac01 #4562, core.workspace_candidate_promotion_standalone #4550, core.workspace_revision_metadata_standalone #4538, backlog.mg_3048.ac01_phrase_lineage #3484, backlog.mg_3048.ac01_lineage_in_export #3485, backlog.mg_3048.ac02_history_closed #3486, backlog.mg_3048.ac02_false_lineage_refused #3487.

| Req | Entry point and caller chain (file:line) | Gate test (labels) | Verdict | Evidence | Gap |
|-----|-----|-----|-----|-----|-----|
| FR-001 | studio Edit > Promote candidate src/gui/mainwindow.cpp:1111 -> promoteCandidateInteractive :3296 -> src/gui/document.cpp:1315 ws::commitPromotion -> src/workspace/candidate_promotion.cpp:101 promote(..., staged.provider) -> document_bridge.cpp:255 req.provider; also midigenesis_ws promotion (src/cli_ws/ws_cli.cpp:2535) | backlog.r8_274.ac01 [tier_gate] Passed | met | promoted version carries the candidate's provider label | — |
| FR-002 | as FR-001 | backlog.r8_274.ac01, core.workspace_candidate_promotion_standalone Passed | met | author, merge kind, parent order and promote decision unchanged | — |
| FR-002a | src/workspace/service.cpp:579 provider allowed only for merge with a promote decision | backlog.r8_274.ac01 Passed | met | other merges still refused ws.service.provider | — |
| FR-003 | as FR-001 (nullopt provider) | backlog.r8_274.ac01 Passed | met | no label in, none out | — |
| FR-004 | phrase lineage (src/workspace phrase_lineage) read by the studio history (MG-3048 path) | backlog.r8_274.ac01 Passed (tests/core_standalone/promotion_credit_check.cpp:89-94 checks the lineage promotion step's model) | met | lineage step names the model | — |
| FR-005 | write-side only | backlog.mg_3048.*, core.workspace_revision_metadata_standalone Passed | met | old versions never rewritten | — |
| FR-006 | test | backlog.r8_274.ac01 Passed (planted-passed-promotion) | met | planted passed route caught in-program | — |
| SC-001 | - | backlog.r8_274.ac01 Passed | met | 4 scenarios plus plant | — |
| SC-002 | - | core.workspace_candidate_promotion_standalone, core.workspace_revision_metadata_standalone, backlog.mg_3048.* Passed | met | regressions pass in gate 3 (MG-508 partial acceptance test not separately identified) | — |

## Open boxes
None: 30 checklist items and 8 tasks ticked, 0 open (judge D).

## Gaps
None. (Note, SC-002: the MG-508 partial-acceptance test was not separately identified by the reader; the other regressions passed in gate 3.)
