# Generator Tools Requirements Checklist: MG-187 Generator tools

**Purpose**: Requirements-quality review of reachability, parameter validation, provenance, candidate safety and evidence
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned. `[x]` means the reviewer judged the requirement-quality criterion satisfied, not that code is done.
`/speckit-implement` reads checklist state but does not modify markers.

## Requirement Completeness

- [x] CHK001 - Are all tools named with their side-effect class and capabilities? [Completeness, Spec Clarifications, contracts/generator-tools.md]
- [x] CHK002 - Is every context argument specified with bounds and default? [Completeness, Spec Clarifications]
- [x] CHK003 - Is the provenance record specified field by field, including how defaults are reported? [Completeness, Spec FR-004, data-model.md]
- [x] CHK004 - Are typed error codes defined for each parameter/context failure? [Completeness, contracts/generator-tools.md]

## Requirement Clarity

- [x] CHK005 - Is "every existing strategy reachable" defined with a concrete oracle (fixture context, seed, fingerprint)? [Clarity, Spec SC-001, Clarifications]
- [x] CHK006 - Is the rule for interpreting a chord item as roman numeral or chord symbol unambiguous? [Clarity, research D4]
- [x] CHK007 - Are the convenience tools' role sets and default strategies specified, including fallback when a default is absent? [Clarity, Spec FR-006, contracts]
- [x] CHK008 - Is the apply region (section xor bar range) and the section-override refusal defined precisely? [Clarity, Spec US4, Clarifications]

## Requirement Consistency

- [x] CHK009 - Is the preview/apply split consistent with the read-only vs candidate-write classes? [Consistency, Spec FR-008]
- [x] CHK010 - Are role register defaults consistent with the catalog fixture conventions? [Consistency, Spec Clarifications]
- [x] CHK011 - Do result bounds (3 000 notes, 256 KiB) agree with the MG-186 bounded-context contract? [Consistency, Spec Clarifications]

## Acceptance Criteria Quality

- [x] CHK012 - Can determinism be verified byte-for-byte? [Measurability, Spec SC-003]
- [x] CHK013 - Is the minimum number of invalid cases specified with their expected codes? [Measurability, Spec SC-002]

## Scenario & Edge Case Coverage

- [x] CHK014 - Are strategy failures on a given context (typed error, no partial output) covered? [Coverage, Spec Edge Cases]
- [x] CHK015 - Are disabled strategies and unknown ids addressed? [Coverage, Spec Edge Cases]
- [x] CHK016 - Is apply behaviour from an existing candidate (chaining) specified? [Coverage, data-model.md]

## Non-Functional: Locks, Security, Offline

- [x] CHK017 - Is it required that apply never mutates the project or writes to disk and respects track/section/note locks? [Locks, Spec FR-007]
- [x] CHK018 - Is base-revision enforcement required for apply? [Locks, Spec US4]
- [x] CHK019 - Is the absence of shell/file/network/process capability required? [Security, Spec FR-008]
- [x] CHK020 - Is the parameter-override limitation of apply documented as a non-goal? [Assumption, Spec Non-goals]

## Dependencies, Evidence & Regression

- [x] CHK021 - Are dependencies on MG-185/MG-186 and the generator registry documented? [Dependency, Spec Assumptions]
- [x] CHK022 - Is the golden refresh limited to added tools and documented? [Regression, plan.md Migration]
- [x] CHK023 - Are red-phase and feature-check evidence logs required? [Evidence, plan.md Gate]
- [x] CHK024 - Is method-origin text reported without claims of quality or clearance? [Constraint, research D3]

## Notes

- Generated in an autonomous run; all items left unchecked for the lead reviewer.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; spot-checked bounded paging and 256 KiB results, read-only vs candidate-write classes with no shell, file, network or process capability, apply tools that go through candidate.create (locks and base revision enforced, nothing written to disk), strategy reachability checked against the registry fingerprints, and golden refreshes that only add tools. At merge, the stdio goldens were regenerated for the 268-strategy catalog (only strategy-id enums changed) and the lock note was updated: the transaction engine now refuses revise_chord on plan-locked bars of unrealised harmonies too.
