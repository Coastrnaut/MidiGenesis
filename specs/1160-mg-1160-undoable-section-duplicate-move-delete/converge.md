# Outside converge: MG-1160
Date: 2026-12-24. Commit: 8d6b3e0d23 (gate 3's commit). Batch: conv-r batch-00 (outside reader, owner decision 450; decision 446, dialogue A, A1-A3).
Readers: outside reader of conv-r batch-00 (verdicts-00.tsv, outcome-00.tsv); box judge D (judge-D-verdicts.tsv).
Outcome: converged
Skill result: converged
This replaces the outside converge.md of commit e11b63f439, which read its results from join-r1-product.log; that version stays in Git history.

Gate: gate 3, run 20261224T145510Z (.autonomy/evidence/MG-1807/20261224T145510Z/test-product.log). Test lines confirmed Passed there:
core.section_edit #4600, workspace.section_ops_undo #4601, test_section_edit_panel #1804, test_group3_studio_journey #1630.

| Req | Entry point and caller chain (file:line) | Gate test (labels) | Verdict | Evidence | Gap |
|-----|-----|-----|-----|-----|-----|
| FR-001 | Section editing panel: src/gui/section_edit_panel.cpp:41 (Delete with its bars) -> commit :300 -> arrange section edit src/arrange/section_edit.cpp | core.section_edit; workspace.section_ops_undo [tier_gate] Passed | met | Delete with onset-bar ownership, locks and stale-preview refusal (section_ops_undo_check.cpp:143-193). | — |
| FR-002 | Section editing panel: src/gui/section_edit_panel.cpp:41 (Delete with its bars) -> commit :300 -> arrange section edit src/arrange/section_edit.cpp | core.section_edit [tier_gate] Passed | met | Material removed and later bars shifted; summary counts checked (section_edit_check.cpp:324-350, :489). | — |
| FR-003 | panel commit -> workspace (document_bridge) | workspace.section_ops_undo; test_section_edit_panel [tier_gate] Passed | met | versions +1 and undoDepth +1 per op (section_ops_undo_check.cpp:102; test_section_edit_panel.cpp:91). | — |
| FR-004 | as FR-003 | workspace.section_ops_undo [tier_gate] Passed | met | Undo/redo restore exact content, singly and as a chain of three, and after reopen (:87-132). | — |
| FR-005 | section_edit.cpp lock checks | core.section_edit; workspace.section_ops_undo [tier_gate] Passed | met | Locked track, locked section and locked note refused unchanged (section_edit_check.cpp:199,519; undo check :143-144). | — |
| FR-006 | section_edit.cpp | core.section_edit [tier_gate] Passed | met | section.last_section refused unchanged (section_edit_check.cpp:510; undo check :145). | — |
| FR-007 | section_edit_panel.cpp:41,224,235 | test_section_edit_panel; test_group3_studio_journey [tier_gate] Passed | met | Delete offered in the panel with preview/commit; journey test selects it (test_group3_studio_journey.cpp:146). | — |
| FR-008 | n/a (test) | workspace.section_ops_undo [tier_gate] Passed | met | Registered tests/arrangement.cmake:17; covers the eight listed cases. | — |
| FR-009 | workspace snapshot content | workspace.section_ops_undo [tier_gate] Passed | met | Head compares score/envelope content, not revision id (:21-34). | — |
| FR-010 | section_edit_panel.cpp:224 | core.section_edit [tier_gate] Passed | met | Delete with a keep-in-place policy refused section.bad_policy (section_edit_check.cpp:511-512). | — |
| FR-011 | section_edit.cpp carry-over | core.section_edit [tier_gate] Passed | met | checkDeleteOrder covers bank-before-program, parameter sequences, shared channel, song key (section_edit_check.cpp:321-394). | — |
| FR-012 | section_edit.cpp:651 | core.section_edit [tier_gate] Passed | met | Move refused section.meter_varies (:627); bar named in the shared message (:651), text asserted for delete (:517). | — |
| FR-013 | section_edit.cpp | core.section_edit [tier_gate] Passed | met | Controller-only change on locked track refused (section_edit_check.cpp:521-528). | — |
| FR-014 | section_edit.cpp:343-497 pickupsInto | core.section_edit [tier_gate] Passed | met | All three pickup notices asserted (section_edit_check.cpp:420-423). | — |
| SC-001 | as FR-004 | workspace.section_ops_undo Passed | met | — | — |
| SC-002 | as FR-005/006 | workspace.section_ops_undo; core.section_edit Passed | met | — | — |
| SC-003 | as FR-011 | core.section_edit Passed | met | On the planted test songs only. | — |
| SC-004 | as FR-003 | workspace.section_ops_undo Passed | met | — | — |

## Open boxes
tasks.md: 10 ticked, 0 open. checklists/requirements.md:27 was open; judge D: right (US1 scenario 4, spec.md:80-81, now checks FR-014), ticked with this record.

## Gaps
None. (Note, SC-003: shown on the planted test songs only.)
