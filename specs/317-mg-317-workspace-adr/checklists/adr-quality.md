# ADR Requirements Quality Checklist: MG-317 Workspace ADR

**Purpose**: Reviewer-owned unit tests for the requirements of the workspace ADR (alternatives, single authority,
invariants, durability, privacy, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the work
is done. Generated unchecked for the lead.

## Requirement Completeness

- [x] CHK001 - Is the single authoritative store named without an "or" between candidate stores? [Completeness, Spec §FR-001]
- [x] CHK002 - Are all eight state categories (score, plan, constraints, locks, revisions, tasks, candidates, decisions) explicitly placed in the authoritative store? [Completeness, Spec §FR-001]
- [x] CHK003 - Is every component that holds a mutable score today required in the ownership table, with the list of components stated? [Completeness, Spec §FR-005, data-model.md]
- [x] CHK004 - Are the comparison criteria enumerated (at least eight) rather than left to the author? [Completeness, Spec §FR-002]
- [x] CHK005 - Is the module placement of each Qt-free contract (IDs, schema text, envelope, blob port, service API) specified? [Completeness, Spec §FR-004]
- [x] CHK006 - Are backup and minimum-version requirements specified for the chosen adapter? [Completeness, Spec §FR-013]

## Requirement Clarity

- [x] CHK007 - Is "no competing mutable score copies" defined operationally (reader of published snapshots vs. requester of commits)? [Clarity, Spec §US1]
- [x] CHK008 - Is "detached plan" defined so that a reviewer can tell when it applies? [Clarity, Spec §FR-006]
- [x] CHK009 - Is "pinned" defined (what pins the SQLite version for each alternative)? [Clarity, Spec §Clarifications]
- [x] CHK010 - Is the observation method required for every availability finding? [Clarity, Spec §US3]

## Requirement Consistency

- [x] CHK011 - Is the CLI/MCP rule (FR-014) consistent with the MG-009 architecture guards in the build? [Consistency, Spec §FR-014]
- [x] CHK012 - Are durability settings consistent with autocreator.md section 5 item 5 (WAL, FULL, foreign keys ON)? [Consistency, Spec §FR-007]
- [x] CHK013 - Is the .mgproj v1 role (import/export derivative) consistent between the ADR requirements and the assumptions? [Consistency, Spec §FR-001, Assumptions]

## Acceptance Criteria Quality

- [x] CHK014 - Can SC-002 (3 x 8 assessed cells with resolvable sources) be measured mechanically? [Measurability, Spec §SC-002]
- [x] CHK015 - Is the negative-fixture requirement specific about which omissions must be rejected? [Measurability, Spec §FR-011]
- [x] CHK016 - Is SC-005 (zero downloads/network) verifiable from recorded evidence? [Measurability, Spec §SC-005]

## Scenario and Edge Case Coverage

- [x] CHK017 - Are requirements defined for an effective SQLite version below the minimum? [Edge Case, Spec §Edge Cases]
- [x] CHK018 - Are network-share/sync-folder placement and second-instance access addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK019 - Are storage failure states (disk full, permission, corruption) tied to pausing billable work? [Exception Flow, Spec §Edge Cases]
- [x] CHK020 - Is the future migration to a vendored pinned SQLite described without changing contracts? [Recovery, Spec §Edge Cases]

## Non-Functional, Privacy and Human Control

- [x] CHK021 - Is it required that no credentials or personal paths are stored in the workspace? [Privacy, Gap]
- [x] CHK022 - Is it required that hashes are never treated as authorization? [Security, Spec §FR-009]
- [x] CHK023 - Is the claim boundary explicit (no measured durability or power-loss guarantee in this feature)? [Honesty, Spec §Assumptions]
- [x] CHK024 - Is human approval preserved as the only path to change accepted music (approval through compare-and-commit)? [Human control, Spec §FR-006]

## Dependencies and Assumptions

- [x] CHK025 - Is the sequencing divergence recorded with its justification? [Dependency, Spec §FR-010]
- [x] CHK026 - Is the owner decision needed for vendoring a SQLite amalgamation identified as a blocker only for that path? [Assumption, Spec §Clarifications]
- [x] CHK027 - Are prior regressions (core-only build, existing CTest) required to stay green? [Regression, Spec §SC-004]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; spec cross-checked against the feature's checker or native tests and its research note.
