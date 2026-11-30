# Diversity Search Requirements Quality Checklist: MG-279 Diversity search

**Purpose**: Reviewer-owned "unit tests for the requirements" of the diversity search candidates (oracles, report, locks, constraints, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the implementation is complete. Generated unchecked; depth Standard; audience: lead reviewer (PR).

## Requirement Completeness

- [x] CHK001 - Are the novelty definition, admission rule and capacity bound fully specified? [Completeness, Spec §FR-001]
- [x] CHK002 - Are grid binning, clamping, cell numbering and elite replacement specified? [Completeness, Spec §FR-002]
- [x] CHK003 - Is the crowding pairing and replacement rule specified, including ties? [Completeness, Spec §FR-003]
- [x] CHK004 - Are all report fields defined with their meaning and when they are known? [Completeness, Spec §FR-005]

## Requirement Clarity

- [x] CHK005 - Is the per-generation loop of each method defined precisely? [Clarity, Spec §Clarifications]
- [x] CHK006 - Is the final set of each method defined? [Clarity, Spec §Clarifications]
- [x] CHK007 - Is the evaluation budget accounting (seed, refused variations) unambiguous? [Clarity, Spec §Clarifications]
- [x] CHK008 - Is the handling of unknown metric values in descriptors stated? [Clarity, Spec §FR-006]

## Requirement Consistency

- [x] CHK009 - Is the "research candidate, not wired into defaults" requirement consistent across spec, plan and context? [Consistency, Spec §FR-008]
- [x] CHK010 - Are lock guarantees consistent with MG-277 (variation only through catalog operators)? [Consistency, Spec §US3]

## Acceptance Criteria Quality

- [x] CHK011 - Is the toy oracle exact (known optimum, known coverage), not approximate? [Measurability, Spec §SC-001]
- [x] CHK012 - Are the novelty and crowding thresholds (60 cells, both peaks) justified and measurable? [Measurability, Spec §SC-002, §SC-003]
- [x] CHK013 - Is determinism stated with its exception (time budget)? [Measurability, Spec §FR-004]

## Scenario and Edge Case Coverage

- [x] CHK014 - Are invalid grids, descriptors and fitness values covered by typed errors? [Edge Case, Spec §FR-007]
- [x] CHK015 - Are cancellation and budget exhaustion covered? [Coverage, Spec §Edge Cases]
- [x] CHK016 - Is behaviour defined when every variation is refused (for example a fully locked composition)? [Edge Case, Gap]

## Non-Functional, Dependencies and Constraints

- [x] CHK017 - Is the offline, Qt-free requirement stated? [Non-Functional, Spec §FR-008]
- [x] CHK018 - Are primary sources recorded with claims and limitations, and is their verification status stated honestly? [Traceability, research.md]
- [x] CHK019 - Is the reason for using baseline metrics only (cost of audio families) documented? [Assumption, research.md]
- [x] CHK020 - Is the evidence for the native gates specified? [Traceability, Plan §Constitution Check]

## Notes

- Reviewer-owned; `/speckit-implement` reads but never toggles these markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; spot-checked exact per-operator change/preserve postconditions with lock audits on a copy, crossover origins recorded per note and chord, the exact toy oracle for diversity search, and region-restricted refinement through catalog operators only. The MG-279/280 primary sources are recorded honestly as pending register verification (follow-up for the lead).
