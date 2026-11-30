# Harmony Tools Requirements Checklist: MG-188 Harmony tools

**Purpose**: Requirements-quality review of known examples, lock refusal, determinism, bounds and evidence
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned. `[x]` means the reviewer judged the requirement-quality criterion satisfied, not that code is done.
`/speckit-implement` reads checklist state but does not modify markers.

## Requirement Completeness

- [ ] CHK001 - Are all six tools named with class and capabilities? [Completeness, Spec Clarifications, contracts/harmony-tools.md]
- [ ] CHK002 - Are inputs, bounds and defaults defined for every tool (styles, cadences, voice ranges, revision limits)? [Completeness, Spec Clarifications, data-model.md]
- [ ] CHK003 - Are error codes defined for each invalid input class? [Completeness, contracts/harmony-tools.md]

## Requirement Clarity

- [ ] CHK004 - Are the known examples stated with exact expected answers (spellings, pivot function, cadence shapes)? [Clarity, Spec US1, plan.md Fixtures]
- [ ] CHK005 - Is "plan-declared lock" defined precisely (which harmony, which bar numbering)? [Clarity, Spec Clarifications, contracts Lock rules]
- [ ] CHK006 - Is the difference between requested and formed cadence defined and reported? [Clarity, Spec FR-005, research D4]
- [ ] CHK007 - Is "minimal total movement" defined with a measurable quantity? [Clarity, Spec FR-002]

## Requirement Consistency

- [ ] CHK008 - Are lock rules consistent between the spec's US2 and the contract's two-layer rule? [Consistency]
- [ ] CHK009 - Is the bar numbering of revisions consistent with the MGL expanded-progression numbering? [Consistency, data-model.md]

## Acceptance Criteria Quality

- [ ] CHK010 - Is the minimum number of known examples quantified? [Measurability, Spec SC-001]
- [ ] CHK011 - Is "no candidate stored on refusal" measurable? [Measurability, Spec SC-002]

## Scenario & Edge Case Coverage

- [ ] CHK012 - Are all-or-nothing semantics for multi-revision requests specified? [Coverage, Spec US2 AC3]
- [ ] CHK013 - Are impossible voicings, same-key modulations and fully-locked substitutions addressed? [Edge Case, Spec Edge Cases]
- [ ] CHK014 - Are revisions inside repeat groups or beyond the progression addressed? [Edge Case, Spec Edge Cases]

## Non-Functional: Locks, Security, Offline

- [ ] CHK015 - Is it required that the project and files are never changed by harmony tools? [Locks, Spec FR-006]
- [ ] CHK016 - Is base-revision enforcement required? [Locks, Spec FR-006]
- [ ] CHK017 - Is the absence of shell/file/network/process capability required? [Security, Spec FR-007]
- [ ] CHK018 - Is determinism (seeded) required for every random operation? [Spec FR-001, FR-004, FR-007]

## Dependencies, Evidence & Regression

- [ ] CHK019 - Is reuse of the theory library and MGL engine without modification documented? [Dependency, Spec Non-goals]
- [ ] CHK020 - Is the observation of the engine's handling of compiled plan locks required to be recorded? [Evidence, Spec Clarifications]
- [ ] CHK021 - Are golden refresh and evidence logs required? [Regression, plan.md Gate]
- [ ] CHK022 - Are style grammars stated to be library-original (no copied progressions)? [Constraint, plan.md Constitution Check]

## Notes

- Generated in an autonomous run; all items left unchecked for the lead reviewer.
