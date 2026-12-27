# Outside converge: MG-4133
Date: 2026-12-24. Commit: 8d6b3e0d23 (gate 3's commit). Batch: conv-r batch-07 (outside reader, owner decision 450; decision 446, dialogue A, A1-A3).
Readers: outside reader of conv-r batch-07 (verdicts-07.tsv, outcome-07.tsv); box judge B (judge-B-verdicts.tsv).
Outcome: converged
Skill result: converged
This replaces the outside converge.md of commit d6d3282810, which read its results from join-r1-product.log; that version stays in Git history.

Gate: gate 3, run 20261224T145510Z (.autonomy/evidence/MG-1807/20261224T145510Z/test-product.log). Test lines confirmed Passed there:
core.candidate_records #1007, test_ai_verbs_gui #1543, cli.studio.chart_patch #4151, core.chart_patch #4147.

| Req | Entry point and caller chain (file:line) | Gate test (labels) | Verdict | Evidence | Gap |
|-----|-----|-----|-----|-----|-----|
| FR-001 | studio window: src/gui/studio_shell.cpp:1327 (AiVerbPanel) -> src/gui/ai_verb_panel.cpp:762 flow_->keep -> src/generators/candidate_record.cpp:182-187; also studio chart patch (cli.studio.chart_patch) | core.candidate_records (tier_gate, passed); test_ai_verbs_gui controllerOnlyEditIsKept (tier_gate, passed); cli.studio.chart_patch, core.chart_patch (tier_gate, passed) | met | candidate_record.cpp:183 refuses candidate.unchanged only when songChanges is empty; candidate_record_check.cpp:417-433 keeps curve and bend, refuses id-counter-only | — |
| FR-002 | studio window: src/gui/studio_shell.cpp:1327 (AiVerbPanel) -> src/gui/ai_verb_panel.cpp:762 flow_->keep -> src/generators/candidate_record.cpp:182-187 | core.candidate_records (tier_gate, passed) | met | candidate_record.cpp:186-187 sets resultContent unless notes-only and chart text equal; line 171 writes the line only when set; candidate_record_check.cpp:377,426,437-446 | — |
| FR-003 | studio: src/gui/ai_verb_panel.cpp applyResult; Kept candidates tab (CandidateFlowPanel) undo | test_ai_verbs_gui controllerOnlyEditIsKept (tier_gate, passed) | met | test_ai_verbs_gui.cpp:615-626 applies, finds the candidate in a new CandidateFlowPanel on the same song and undoes it; candidate_record.cpp:246,320 check resultContent on read | — |
| FR-004 | src/gui/ai_verb_panel.cpp:767-768 | test_ai_verbs_gui (tier_gate, passed) | met | "Kept as candidate %1 (changes: %2)." with songChangeText; test line 612 checks "(changes: controllers)" | — |
| FR-005 | src/gui/ai_verb_panel.cpp:735-742 notStored (keep refusal 763, store open failure 747) | test_ai_verbs_gui notKeptReplyStaysReadable, storeThatCannotBeOpened (tier_gate, passed) | met | preview_->show(c, "Not kept (%1): %2", false); ai_verb_preview.cpp:163 Apply needs keptOk_; test 678-690 checks text, Apply off, Cancel on, calls()==1 | — |
| SC-001 | as FR-001/FR-003 | test_ai_verbs_gui controllerOnlyEditIsKept (tier_gate, passed) | met | loop over section_controller.txt and section_bend.txt: kept, applied, undone (test_ai_verbs_gui.cpp:599-627) | — |
| SC-002 | as FR-001 | core.candidate_records; test_ai_verbs_gui nothingChangedStillRefused (tier_gate, passed) | met | candidate_record_check.cpp:432-433; test_ai_verbs_gui.cpp:644 ai.verb.no_op | — |
| SC-003 | n/a (planted fault) | core.candidate_records (tier_gate, passed) | met | by reading: keepsEveryChange CHECK(c.ok()) fails under a note-only comparison; the plant run itself is only a claim in tasks.md T015 | — |
| SC-004 | as FR-002 | core.candidate_records recordsKeptBefore (tier_gate, passed) | met | candidate_record_check.cpp:369-380 record text without result-content line, id = hash of it | — |
| SC-005 | as FR-005 | test_ai_verbs_gui (tier_gate, passed) | met | provider->calls()==1 before and after a 300 ms wait (test_ai_verbs_gui.cpp:686-688) | — |

## Open boxes
None: tasks.md T001-T020 and both checklists have 0 open boxes (judge B).

## Gaps
None. (Note: the SC-003 planted run is a claim in tasks.md T015; the reader confirmed by reading that the test fails under a note-only comparison.)
