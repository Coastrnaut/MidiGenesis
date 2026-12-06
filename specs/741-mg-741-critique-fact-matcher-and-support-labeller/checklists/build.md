# Build Checklist: Critique fact matcher and support labeller

**Purpose**: Requirements quality for the MG-741 matcher before tasks and implement (reviewer, standard depth)
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-writing criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 Are all four labels and every reason value enumerated in one place? [Completeness, Spec §FR-002]
- [ ] CHK002 Is the input fact set (kinds, fields, section spans, post-change facts) fully specified? [Completeness, Spec §FR-002]
- [ ] CHK003 Is it specified which fact a statement uses when a metric has several facts (metric, located, direction)? [Completeness, Spec §Edge Cases]
- [ ] CHK004 Is the content of the validation report (counts, confusion, disagreement list, set hash) defined? [Completeness, Spec §Key Entities]
- [ ] CHK005 Is the handling of rises/falls statements, for which no fact kind exists, specified? [Gap]
- [ ] CHK006 Is it specified whether validation statements come from the splitter run on the text or from the construction fields? [Gap]

## Requirement Clarity

- [ ] CHK007 Is the number tolerance stated as a formula with the precision rule for decimals, percents and integers? [Clarity, Spec §FR-003, §Edge Cases]
- [ ] CHK008 Is "wrong locator" defined for both section names and bar spans? [Clarity, Spec §Edge Cases]
- [ ] CHK009 Is the labelling order unambiguous when a statement carries a locator, a direction and a number at once? [Clarity, Spec §FR-003]
- [ ] CHK010 Is "unknown metric" defined by a closed alias source rather than by judgement? [Clarity, Spec §FR-004]

## Requirement Consistency

- [ ] CHK011 Do the acceptance scenarios agree with the FR-003 order (e.g. wrong_bar items with a true number are contradicted)? [Consistency, Spec §US1, §FR-003]
- [ ] CHK012 Are the advice rules in Clarifications, Edge Cases and FR-003 consistent (not_checkable vs prediction)? [Consistency, Spec §Clarifications]
- [ ] CHK013 Do the spec, plan and contract use the same test name `core.r6_critique_match` and report path? [Consistency, Spec §FR-005]

## Acceptance Criteria Quality

- [ ] CHK014 Is the "constructed contradicted or unsupported labelled supported" failure measurable as a count with target 0? [Measurability, Spec §SC-001]
- [ ] CHK015 Is the first-run freeze testable (what --write does when the report already exists)? [Measurability, Spec §FR-005, §US2]
- [ ] CHK016 Is a performance target stated with a number? [Gap, Non-Functional]

## Scenario and Edge Case Coverage

- [ ] CHK017 Are failure paths specified for a manifest hash mismatch and a missing set file? [Coverage, Spec §US2]
- [ ] CHK018 Is the empty input case (no statements, no facts for the song) addressed? [Edge Case, Gap]

## Non-Functional, Dependencies and Assumptions

- [ ] CHK019 Are offline, 0 USD, no-provider and no-silent-fallback constraints stated? [Non-Functional, Spec §FR-007, §Clarifications]
- [ ] CHK020 Is the Qt-free core constraint and its guard named? [Non-Functional, Spec §FR-001]
- [ ] CHK021 Are the MG-723 and MG-701 predecessors and the "implement waits" rule documented? [Dependency, Spec §Assumptions]
- [ ] CHK022 Is the evidence (test log and report) named? [Traceability, Gap]

## Notes

- `/speckit-implement` reads checklist state and does not change markers.
