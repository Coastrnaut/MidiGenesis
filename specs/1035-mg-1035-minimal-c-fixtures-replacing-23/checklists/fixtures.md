# Fixtures Requirements Quality Checklist: MG-1035

**Purpose**: Requirements quality for the history proof, native fixture equivalence, mutants and faults, mutation-group
retention, cost disclosure and the no-change rule for frozen archives
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implemented.

## Requirement Completeness

- [ ] CHK001 Is each of R8F25-AC01..AC06 mapped to at least one requirement and one named test? [Traceability, Spec §FR-001..FR-011]
- [ ] CHK002 Is the named commit of the history proof stated, together with what is proven at it and at its parent? [Completeness, Spec §FR-001]
- [ ] CHK003 Are the failure words of the history check (missing, hash, path set, manifest) all defined? [Completeness, Spec §FR-002]
- [ ] CHK004 Is the test that runs the mutation-group report named in the spec? [Gap, Spec §SC-005]
- [ ] CHK005 Is the self-test of the history check (planted defects) named in the spec? [Gap, Spec §SC-003]
- [ ] CHK006 Are the evidence files for every AC named? [Completeness, Plan §Project Structure]

## Requirement Clarity

- [ ] CHK007 Is "equivalent" defined measurably (same paths, same sha256, same verdict)? [Clarity, Spec §Clarifications]
- [ ] CHK008 Is "minimal" for the pilot stated honestly, including that the source form may be larger than the archive? [Clarity, Spec §Assumptions]
- [ ] CHK009 Is the planted behaviour mutant defined precisely enough that a hash-only failure does not count? [Clarity, Spec §FR-005]
- [ ] CHK010 Is "skip" without history defined as a non-pass outcome? [Clarity, Spec §FR-002]

## Requirement Consistency

- [ ] CHK011 Do FR-001 and the US1 acceptance scenario describe the same history chain? [Consistency, Spec §FR-001, §US1]
- [ ] CHK012 Are the test names consistent between spec, plan and contracts? [Consistency]
- [ ] CHK013 Is the retirement status (`proposed`, prune at X06) consistent between Clarifications, FR-009 and SC-007? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK014 Are all success criteria countable (n of n) rather than qualitative? [Measurability, Spec §SC-001..SC-007]
- [ ] CHK015 Does the cost requirement fix the number of samples and the measured quantities? [Measurability, Spec §FR-008]

## Scenario and Edge Case Coverage

- [ ] CHK016 Are write faults, a missing file and the existing crash/not_estimable cases all covered? [Coverage, Spec §US3]
- [ ] CHK017 Are pre-existing output folders and unlisted extra files addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK018 Is the case of a mutation group whose case file is absent defined (blocks prune)? [Coverage, Spec §US2-3]

## Non-Functional, Dependencies and Constraints

- [ ] CHK019 Is the no-change rule for archives, registry, manifests, pins, dispositions and frozen records explicit and provable? [Completeness, Spec §FR-009, §SC-007]
- [ ] CHK020 Are the pruning rules for any folder walk and the no-provider/no-holdout constraint stated? [Completeness, Spec §FR-011, §Assumptions]
- [ ] CHK021 Is the dependency on full git history (CI fetch depth) documented as an assumption? [Assumption, Spec §Assumptions]
- [ ] CHK022 Are the 22 unconverted entries required to be listed with size, file count and reason? [Completeness, Spec §FR-010]
