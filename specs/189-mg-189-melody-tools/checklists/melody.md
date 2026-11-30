# Melody Tools Requirements Checklist: MG-189 Melody tools

**Purpose**: Requirements-quality review of exact spans, pitch range, determinism, candidate safety and evidence
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned. `[x]` means the reviewer judged the requirement-quality criterion satisfied, not that code is done.
`/speckit-implement` reads checklist state but does not modify markers.

## Requirement Completeness

- [ ] CHK001 - Are all six tools named with class and capabilities? [Completeness, Spec Clarifications, contracts/melody-tools.md]
- [ ] CHK002 - Are inputs, bounds and defaults specified for every tool? [Completeness, data-model.md]
- [ ] CHK003 - Are error codes defined for every invalid input class? [Completeness, contracts/melody-tools.md]

## Requirement Clarity

- [ ] CHK004 - Is the span defined exactly in ticks with inclusive/exclusive boundaries? [Clarity, Spec Clarifications]
- [ ] CHK005 - Is the order of confinement steps (drop, shorten, fold, drop) unambiguous? [Clarity, Spec Clarifications, research D1]
- [ ] CHK006 - Is the rule for registers narrower than an octave defined? [Clarity, Spec Edge Cases]
- [ ] CHK007 - Is the tonic placement for motifs defined? [Clarity, Spec Clarifications]
- [ ] CHK008 - Is the counterpoint layout (one note per bar) and violation reporting defined? [Clarity, Spec Clarifications]

## Requirement Consistency

- [ ] CHK009 - Are span/register guarantees stated identically for all read-only tools? [Consistency, contracts Guarantees]
- [ ] CHK010 - Is the motif output format consistent with what the apply tool accepts (pitch names, rhythm)? [Consistency, research D3]

## Acceptance Criteria Quality

- [ ] CHK011 - Is the coverage matrix (tools × seeds × settings) quantified? [Measurability, Spec SC-001]
- [ ] CHK012 - Is seed sensitivity measurable (at least one of five seeds differs)? [Measurability, Spec SC-002]
- [ ] CHK013 - Are constrained-melody and counterpoint rule outcomes measurable? [Measurability, Spec SC-003]

## Scenario & Edge Case Coverage

- [ ] CHK014 - Are infeasible constraints and failed counterpoint searches addressed? [Edge Case, Spec Edge Cases]
- [ ] CHK015 - Are invalid variation inputs (outside span or register) addressed? [Edge Case, Spec Edge Cases]
- [ ] CHK016 - Are motif/rhythm length mismatches and invalid names addressed? [Edge Case, Spec Edge Cases]

## Non-Functional: Locks, Security, Offline

- [ ] CHK017 - Is it required that motif replacement respects locks and the base revision and writes nothing to disk? [Locks, Spec FR-008]
- [ ] CHK018 - Is the absence of shell/file/network/process capability required? [Security, Spec FR-009]
- [ ] CHK019 - Are result size bounds stated? [Spec FR-009, contracts Guarantees]

## Dependencies, Evidence & Regression

- [ ] CHK020 - Is reuse of generators and the MGL engine without modification documented? [Dependency, Spec Assumptions]
- [ ] CHK021 - Are golden refresh and evidence logs required? [Regression, plan.md Gate]
- [ ] CHK022 - Is it stated that no melody is copied from existing works? [Constraint, plan.md Constitution Check]

## Notes

- Generated in an autonomous run; all items left unchecked for the lead reviewer.
