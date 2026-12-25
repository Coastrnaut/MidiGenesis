# Outside converge: MG-3944
Date: 2026-12-24. Commit: 8d6b3e0d23 (gate 3's commit). Batch: conv-r batch-06 (outside reader, owner decision 450; decision 446, dialogue A, A1-A3).
Readers: outside reader of conv-r batch-06 (verdicts-06.tsv, outcome-06.tsv); box judge C (judge-C-eng-verdicts.tsv).
Outcome: converged
Skill result: converged
This replaces the outside converge.md of commit 19205a3ed2, which read its results from join-r1-product.log; that version stays in Git history.

Gate: gate 3, run 20261224T145510Z (.autonomy/evidence/MG-1807/20261224T145510Z/test-product.log). Test lines confirmed Passed there:
test_template_screening #1848, test_template_panel #1847.

| Req | Entry point and caller chain (file:line) | Gate test (labels) | Verdict | Evidence | Gap |
|-----|-----|-----|-----|-----|-----|
| FR-001 | studio shell Templates tab (src/gui/studio_shell.cpp:1222) -> TemplatePanel -> refill src/gui/template_panel.cpp:174 -> screeningRowSuffix :45-50 | test_template_screening (tier_gate; passed gate 3) slot rowsCountTheCoreHits | met | suffix from explainTemplateScreening count with the three wordings | — |
| FR-002 | studio shell Templates tab (src/gui/studio_shell.cpp:1222) -> TemplatePanel -> showScreening template_panel.cpp:71-88 -> screeningAreaText :52-58 | test_template_screening (tier_gate; passed gate 3) slots areaEqualsTheCoreNotice, emptyFilterEmptiesTheArea | met | heading plus core notice text; cleared when no template | — |
| FR-003 | studio shell Templates tab (src/gui/studio_shell.cpp:1222) -> TemplatePanel -> updatePreview/applyTemplate refusal -> showScreening template_panel.cpp:77-86 | test_template_screening (tier_gate; passed gate 3) slot typedValueIsExplained | met | "In the value typed for <label>:" plus core notice, in parameter order, only for the three screening codes (template_panel.cpp:34) | — |
| FR-004 | studio shell Templates tab (src/gui/studio_shell.cpp:1222) -> TemplatePanel -> template_panel.cpp:83 (empty explanation skipped) | test_template_screening (tier_gate; passed gate 3) slot otherRefusalAddsNothing | met | no text of the panel's own when the core explains nothing | — |
| FR-005 | studio shell Templates tab (src/gui/studio_shell.cpp:1222) -> TemplatePanel -> template_panel.cpp:177 | test_template_screening (tier_gate; passed gate 3) slot rowsCountTheCoreHits (tooltips equal screeningAreaText) | met | tooltip set per row | — |
| FR-006 | studio shell Templates tab (src/gui/studio_shell.cpp:1222) -> TemplatePanel -> label template_panel.cpp:115-118, exposeLabelTextTree :138 | test_template_screening (tier_gate; passed gate 3) slot areaEqualsTheCoreNotice (tests/gui/test_template_screening.cpp:81-82) | met | word-wrapped label, description "Template screening", empty accessible name | — |
| FR-007 | studio shell Templates tab (src/gui/studio_shell.cpp:1222) -> TemplatePanel | test_template_screening (tier_gate; passed gate 3); test_template_panel (tier_gate; passed gate 3) | met | only label, row text and tooltip added; existing panel test passed unchanged | — |
| SC-001 | as FR-001/FR-002 | test_template_screening (tier_gate; passed gate 3) slots rowsCountTheCoreHits, areaEqualsTheCoreNotice | met | planted templates give nothing found / 2 findings / 1 finding and the core text | — |
| SC-002 | as FR-001 | test_template_screening (tier_gate; passed gate 3) slot builtinsAreClean | met | asserted for every built-in row | — |
| SC-003 | as FR-003/FR-004 | test_template_screening (tier_gate; passed gate 3) slots typedValueIsExplained, otherRefusalAddsNothing | met | both cases asserted | — |
| SC-004 | - | test_template_panel (tier_gate; passed gate 3) | met | passed | — |

## Open boxes
tasks.md: 10 of 10 ticked. checklists/requirements.md:27 was open; judge C: right (US1 scenario 4 now checks FR-005 and FR-006), ticked with this record.

## Gaps
None. (Residue, not blocking, judge C: FR-006 'word-wrapped' and FR-007 'nothing is sent' have no scenario of their own.)
