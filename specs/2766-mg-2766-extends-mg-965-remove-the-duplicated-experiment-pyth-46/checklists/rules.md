# Rules and Planted Coverage Checklist: MG-2766

**Purpose**: requirements quality of the input-builder readability and order rules
**Created**: 2026-12-12
**Ownership**: `[x]` = reviewer judged the item met (lead brief: agent evaluates before analyze).

## Completeness

- [x] CHK001 Are all six rules (lines, steps, cpp-file, analyze, import, order) named with their thresholds or phrases? [Spec §FR-001..FR-004]
- [x] CHK002 Is one planted input defined per rule, with its expected rule (7 total)? [Spec §FR-005, contracts]
- [x] CHK003 Is AC-2 (the wording note) mapped to a named test and owner? [Spec §FR-006, US3]

## Clarity

- [x] CHK004 Is "opening description" defined in plain words? [Clarifications]
- [x] CHK005 Is "first Round 7 id" defined so shared-command ids are excluded? [Spec §Edge Cases, research.md]
- [x] CHK006 Is import detection defined without a pattern language? [Clarifications]

## Consistency

- [x] CHK007 Do the counts agree across spec, plan and quickstart (5 builders, 42 scripts, 7 planted)? [Spec §SC-001/SC-002, quickstart]
- [x] CHK008 Is the order source (script ids, not git history) consistent between clarifications and research? [Consistency]

## Coverage and Edge Cases

- [x] CHK009 Is a script with no migration id covered? [Spec §Edge Cases]
- [x] CHK010 Is the limit of automation ("readable" beyond these rules is a human judgement, not claimed) stated? [Assumption, Spec §Assumptions]
- [x] CHK011 Are the no-change boundaries (scripts, exemptions, MG-965 folder, frozen pins) stated? [Spec §FR-007, SC-003]

## Notes

- 11/11 evaluated against spec.md, plan.md, research.md and contracts/ on 2026-12-12.
