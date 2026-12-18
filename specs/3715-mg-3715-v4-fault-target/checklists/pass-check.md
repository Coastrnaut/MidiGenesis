# Pass Check Requirements Quality Checklist: MG-3715

**Purpose**: Unit tests for the requirements of the v4 per-title pass check (rules files, term scoring, guards and
refusal codes, F no-rise guards, determinism, the acceptance switch, offline and privacy)
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item satisfied, not that code is done. Reviewed by the feature
agent at the lead's request (autonomous run).

## Requirement Completeness

- [x] CHK001 - Are every field, range and refusal rule of the G rules file specified? [Completeness, Spec §FR-001, data-model]
- [x] CHK002 - Are the F rules file's detectors, lane classes and on/off switches specified? [Completeness, Spec §FR-014]
- [x] CHK003 - Is a refusal code defined for each guard, including the three F guards? [Completeness, Spec §FR-005, §FR-014]
- [x] CHK004 - Are the report's fields (hashes, terms, guards, faults, verdict) all listed? [Completeness, Spec §FR-016, data-model]
- [x] CHK005 - Are both input kinds (chart, MIDI) and how each yields metrics, sections and chords specified? [Completeness, Spec §FR-003, §FR-008, Assumptions]

## Requirement Clarity

- [x] CHK006 - Are both term-score shapes given as exact formulas with their flat parts? [Clarity, Spec §FR-002]
- [x] CHK007 - Is the threshold comparison (≥ or >) stated unambiguously? [Clarity, Spec §FR-005]
- [x] CHK008 - Is "note change" defined precisely enough to count unlocated edits? [Clarity, Spec §FR-007]
- [x] CHK009 - Is "onset shift" bounded (a thirty-second, outside located bars only)? [Clarity, Spec §FR-011]
- [x] CHK010 - Are the counting units of every fault kind defined (per lane and bar, per pair, per note)? [Clarity, Spec §FR-015]
- [x] CHK011 - Is "located cell" defined, including the case with no F rules and no located file? [Clarity, Spec §FR-006, Clarifications]

## Requirement Consistency

- [x] CHK012 - Is F's role consistent everywhere (no-rise guards, never a target, no credit for fewer faults)? [Consistency, Spec §US3, §FR-014, Clarifications]
- [x] CHK013 - Is the code order the same in the spec and the contract? [Consistency, Spec §FR-005, contracts/target.md]
- [x] CHK014 - Do the acceptance-switch requirements avoid changing the existing rule hashes and verdicts? [Consistency, Spec §FR-019, research R8]

## Acceptance Criteria Quality

- [x] CHK015 - Can each guard's acceptance be measured by one planted gaming edit and one in-limit edit? [Measurability, Spec §SC-003]
- [x] CHK016 - Is the threshold boundary acceptance measurable at exactly the threshold? [Measurability, Spec §SC-002]
- [x] CHK017 - Is byte identity of reruns a stated, measurable outcome? [Measurability, Spec §SC-005]

## Scenario and Edge Case Coverage

- [x] CHK018 - Are unknown metrics on v1 and on v4 both covered? [Edge Case, Spec §Edge Cases, §FR-005]
- [x] CHK019 - Are invalid rules files and unreadable inputs separated from FAIL (exit 3 vs 5)? [Exception Flow, Spec §FR-018]
- [x] CHK020 - Is a missing CHART value covered, with and without the rules requiring the floor? [Edge Case, Spec §FR-013]
- [x] CHK021 - Are silent lanes and empty v1 lane-sections covered by the register and note-count guards? [Edge Case, Spec §Edge Cases]

## Non-Functional, Privacy and Offline

- [x] CHK022 - Is a time target stated for one title's check? [Non-Functional, Spec §SC-007]
- [x] CHK023 - Is it stated that no corpus is read and no value is computed from a corpus at check time? [Constraint, Spec §FR-001, §SC-006]
- [x] CHK024 - Is the Qt-free, network-free core stated as a requirement (constitution-mandated)? [Constraint, Spec §SC-006]
- [x] CHK025 - Are shipped rules files required to be labelled synthetic and free of corpus values? [Assumption, Spec §FR-020]

## Notes

- Items are ticked only after the review against spec.md, plan.md, research.md, data-model.md and contracts/target.md.
