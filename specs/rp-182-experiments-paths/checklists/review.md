# Review Checklist: Round 6 plan paths to the flat experiments folder (RP-182)

**Purpose**: Requirements quality for the mapping, frozen-entry preservation, kept strings, batch effects and handoff
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text adequate, not that the work is done.

## Mapping completeness and rule

- [x] CHK001 Is the set of paths the table must cover defined by a fixed source and time (which files, which revision)? [Completeness, Spec §FR-001]
- [x] CHK002 Is the mapping rule ordered so that one old path has exactly one admissible target? [Clarity, Spec §FR-002, Clarifications]
- [x] CHK003 Is the limit on new modules stated as a number, and are the new modules named with their jobs? [Measurability, Spec §SC-004, research D1]
- [x] CHK004 Are paths that leave the experiments folder (dropped, to C++) given defined classes? [Coverage, data-model]
- [x] CHK005 Are folder paths and truncated paths covered? [Edge Case, Spec §Edge Cases]

## Frozen entries and kept strings

- [x] CHK006 Is "frozen entry" defined precisely enough to compare (the hashed `## Exx` block)? [Clarity, Spec §FR-004]
- [x] CHK007 Is the no-refreeze decision stated together with where the mapping is recorded for frozen entries? [Completeness, Spec §FR-004]
- [x] CHK008 Is "dated record" defined so plan text and records can be told apart? [Clarity, Spec §FR-003]
- [x] CHK009 Are the engineering-kept strings listed by name? [Completeness, Spec §FR-007]
- [x] CHK010 Is every kept occurrence required to be listed with its reason? [Traceability, contracts/path-map.md]

## Batch and overlap effects

- [x] CHK011 Does the spec state what happens when shared modules make features' file lists overlap? [Coverage, Spec §Edge Cases]
- [x] CHK012 Is a requirement stated to report every feature whose batch changes, given engineering numbering depends on batches? [Gap]
- [x] CHK013 Is the duplicate-in-one-list case specified? [Completeness, Spec §FR-008]

## Acceptance and handoff

- [x] CHK014 Are the success criteria countable (42 hashes, 0 paths, byte-identical regeneration)? [Measurability, Spec §SC-002, SC-003]
- [x] CHK015 Is the scope of research-owned files bounded (engineering-owned files excluded)? [Scope, plan Constraints]
- [x] CHK016 Is the handoff to engineering (table path and commit id) a stated requirement? [Completeness, Spec §FR-009]
- [x] CHK017 Is the reference revision for the new layout named? [Dependency, Spec §Assumptions]
- [x] CHK018 Is behaviour for a research tool reading a path at run time specified? [Edge Case, Spec §Edge Cases]
