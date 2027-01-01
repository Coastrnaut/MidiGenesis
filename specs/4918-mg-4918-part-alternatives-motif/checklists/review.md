# Review Checklist: MG-4918 part alternatives motif and register

**Purpose**: Requirements-quality review for the outside judge (pass-through, refusal codes, unchanged default, test and plant per scenario)
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned. `[x]` means the reviewer judged the requirement written well; it says nothing about the
code. `/speckit-implement` reads these markers and never changes them.

## Requirement Completeness

- [ ] CHK001 - Do the requirements name every library choice that is passed on (motif, low bound, high bound), and say that none is dropped or changed on the way? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is it stated that each version, not only the first, follows the request? [Completeness, Spec §FR-004]
- [ ] CHK003 - Is the description and parameter-list wording for the new options required and listed for the owner? [Completeness, Spec §FR-006, Assumptions]

## Requirement Clarity

- [ ] CHK004 - Is "equal event hash" defined against a named reference (the library's region regeneration, same spec and seed)? [Clarity, Spec §FR-004]
- [ ] CHK005 - Is the register's unit (MIDI note numbers, both bounds included) and its range stated once and used the same way everywhere? [Clarity, Spec §Clarifications, §Key Entities]

## Requirement Consistency

- [ ] CHK006 - Do the refusal codes and exit codes agree between the acceptance scenarios, FR-002/FR-003, the edge cases and the contract? [Consistency, Spec §AS3-AS5, contracts/part-alternatives-options.md]
- [ ] CHK007 - Does "no new row members" (Clarifications) agree with FR-005 and the contract's output line? [Consistency, Spec §FR-005]

## Acceptance Criteria Quality

- [ ] CHK008 - Can "every output unchanged without the new options" be checked objectively, and is the reference for "unchanged" named? [Measurability, Spec §FR-005, §SC-002]
- [ ] CHK009 - Does each acceptance scenario AS1-AS6 have a named test and a plant that puts today's fault back? [Traceability, Spec §FR-007]

## Scenario and Edge Case Coverage

- [ ] CHK010 - Are the combined cases (motif with register, either with --context-section) covered by a requirement? [Coverage, Spec §Edge Cases]
- [ ] CHK011 - Is it stated that a refusal writes nothing and leaves the song and workspace as they were? [Coverage, Spec §SC-003]
- [ ] CHK012 - Is the case of a version list shorter than asked for (the existing remark) addressed? [Edge Case, Spec §Edge Cases]

## Dependencies and Assumptions

- [ ] CHK013 - Is the dependency on MG-1062's library behaviour (its checks and codes) stated as an assumption, not repeated as new rules? [Assumption, plan §research R1]
