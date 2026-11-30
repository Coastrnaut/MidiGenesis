# Search Requirements Quality Checklist: MG-222 Constrained melody search

**Purpose**: Unit tests for the requirements of the constrained melody search strategies (correctness, oracle, negative paths, determinism, baseline preservation, provenance)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean implementation is complete. Autonomous defaults: depth Standard, audience PR reviewer.

## Requirement Completeness

- [x] CHK001 Is every one of the seven strategies given an explicit, distinct musical guarantee (signature property)? [Completeness, Spec §FR-002..FR-008]
- [x] CHK002 Are all hard rules (scale, range, leap limit, strong-beat chord tones, ending) enumerated per strategy rather than implied? [Completeness, Spec §US1]
- [x] CHK003 Are all failure codes and the conditions producing each documented? [Completeness, Spec §FR-010]
- [x] CHK004 Are resource bounds specified for every search kind (backtracking, beam, budget DP)? [Completeness, Spec §FR-014]

## Requirement Clarity

- [x] CHK005 Is "strong beat" defined for every supported meter (4/4, 3/4, 6/8)? [Clarity, Spec §Assumptions]
- [x] CHK006 Is "phrase" length defined for phrase-based strategies, including a trailing partial phrase? [Clarity, Spec §Clarifications]
- [x] CHK007 Is "uniform sampling" given a measurable acceptance tolerance? [Clarity, Spec §Clarifications]
- [x] CHK008 Is "minimises total weighted motion" defined precisely enough to compare against brute force? [Clarity, Spec §FR-002]

## Requirement Consistency

- [x] CHK009 Do the rule sets in FR-005 (cadence) and FR-004 (bidirectional close) agree on how the tonic is approached? [Consistency]
- [x] CHK010 Is the no-relaxation rule (FR-014) consistent with the catalog requirement that every parameter min/max runs successfully on the fixture? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK011 Are oracle agreement criteria quantified (problem count, agreement rate)? [Measurability, Spec §SC-003]
- [x] CHK012 Is the semantic-difference criterion stated against a concrete existing strategy and seed count? [Measurability, Spec §SC-004]
- [x] CHK013 Is seed variety quantified? [Measurability, Spec §SC-005]

## Scenario and Edge Case Coverage

- [x] CHK014 Are impossible-constraint scenarios specified for each failure code? [Coverage, Spec §US1]
- [x] CHK015 Are empty-harmony and non-4/4 meter scenarios covered by requirements? [Coverage, Spec §Edge Cases]
- [x] CHK016 Is behaviour specified for a register containing exactly one scale tone? [Edge Case, Spec §Edge Cases]

## Non-Functional, Dependencies and Provenance

- [x] CHK017 Is determinism (same seed + input -> identical output) stated as a requirement? [Spec §FR-011]
- [x] CHK018 Is preservation of all 118 baseline IDs and fingerprints an explicit, testable requirement? [Spec §FR-012, §SC-006]
- [x] CHK019 Is provenance required to cite concepts, not code, and to exclude copied melodies? [Spec §Assumptions]
- [x] CHK020 Is the Qt-free core constraint stated? [Spec §FR-013]
- [x] CHK021 Is the effect of the new total on other count-asserting tests (CLI, studio) documented? [Dependency, Spec §Clarifications]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
