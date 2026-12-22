# Transition Report Requirements Quality Checklist: MG-2503

**Purpose**: Validate the requirements for boundary and shape rules, unknown handling, arrival harmony, the unchanged MG-441 curve and planted-fault coverage
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement quality criterion met; it does not mean implementation is done.

## Boundary Rules

- [ ] CHK001 - Are the planned and measured direction thresholds stated numerically and identically? [Clarity, Spec §FR-001]
- [ ] CHK002 - Are the boundary bars named exactly (which bar of each section)? [Clarity, Spec §Clarifications]
- [ ] CHK003 - Is "contradiction" defined so that hold never produces one? [Clarity, Spec §FR-001]
- [ ] CHK004 - Is the clearing of a contradiction after a density edit stated as an acceptance scenario? [Coverage, Spec §US1]

## Shape Rules

- [ ] CHK005 - Is every shape name defined by a rule, with a fixed evaluation order? [Completeness, Spec §FR-002]
- [ ] CHK006 - Is "average hides" defined with a numeric closeness to the target and an exclusion for steady and unknown? [Clarity, Spec §FR-003]

## Unknown Handling

- [ ] CHK007 - Is the measured direction defined when a boundary bar has no material? [Edge Case, Spec §US1]
- [ ] CHK008 - Is the shape defined for sections with fewer than two bars with material? [Edge Case, Spec §US2]
- [ ] CHK009 - Are the no-sections, one-section and no-notes songs addressed? [Edge Case, Spec §Edge Cases]

## Arrival Harmony

- [ ] CHK010 - Is the arrival note defined (melody line, first onset in the section's first bar)? [Clarity, Spec §US3]
- [ ] CHK011 - Are all four arrival outcomes defined, including overlapping chords and empty pitch-class lists? [Completeness, Spec §Clarifications]

## MG-441 Unchanged

- [ ] CHK012 - Is it stated that the MG-441 curve, note text and stored values are unchanged, with a measurable outcome? [Measurability, Spec §FR-006, §SC-004]
- [ ] CHK013 - Is the proxy statement given as fixed text separate from the MG-441 note? [Consistency, Spec §FR-005]

## Planted-Fault Coverage and Scope

- [ ] CHK014 - Is the MG-441 reverted state for the planted tests defined? [Traceability, Spec §Clarifications]
- [ ] CHK015 - Does every built AC name its test? [Traceability, Spec §Clarifications]
- [ ] CHK016 - Are AC-2 and AC-3 explicitly out of scope with the reason and a proposed split? [Assumption, Spec §Scope]
