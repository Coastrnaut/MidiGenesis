# Outside converge: MG-3944

- Date: 2026-12-24
- Commit: 8d6b3e0d23
- Batch: groups-1378-g3 (decision 446, dialogue A, A3; group-brief 5b)
- Reader: outside converge sub-reader (built none of this group)
- Outcome: **converged**

Tests: names and labels from ctest-8d6b-names.tsv; results from join-r1-product.log (product guards, slot-5 at 8d6b3e0d23).

Entry point: studio window Compose area, "Templates" tab (src/gui/studio_shell.cpp:1222 `new TemplatePanel(brief, composer)`)
-> TemplatePanel::refill (row suffix src/gui/template_panel.cpp:174, tooltip :177), screening label :116, refusal
explanations from composer::explainScreening :82 in updatePreview/applyTemplate.

| Item | (a) Product caller | (b) Gate test, labels, result | (c) Promise text checked |
|---|---|---|---|
| FR-001 row suffix from the core list | template_panel.cpp:45, :174 | test_template_screening (tier_gate) Passed (rowsCountTheCoreHits) | " - screening: nothing found / 1 finding / N findings" checked |
| FR-002 explanation area | :116 label, screeningAreaText | same, Passed (areaEqualsTheCoreNotice) | checked |
| FR-003 refusal adds the core's explanation for the typed value | :82 | same, Passed (typedValueIsExplained) | checked |
| FR-004 no own explanation when the core gives none | :82 path only | same, Passed (otherRefusalAddsNothing) | - |
| FR-005 row tooltip = area text | :177 | same, Passed | checked |
| FR-006 word-wrapped text label, accessible | :116 | same, Passed | - |
| FR-007 nothing else changes | - | test_template_panel (tier_gate) Passed | - |
| SC-001..SC-003 | as above | test_template_screening Passed (builtinsAreClean for SC-002) | - |
| SC-004 | - | test_template_panel Passed | - |

No money, consent or egress path (local text screening only). No gap.
