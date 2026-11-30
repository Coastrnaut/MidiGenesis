# Release Regression Requirements Checklist: MG-297 Offline release regression

**Purpose**: Reviewer audit of the requirements quality for the offline release regression (raw logs, clean
regression, offline proof, evidence mapping).
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned. `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does
not mean implementation is complete. Generated unchecked; depth Standard; audience reviewer (lead).

## Requirement Completeness

- [x] CHK001 - Is every regression step named and ordered, including package and evidence mapping? [Completeness, Spec §FR-001]
- [x] CHK002 - Are the manifest fields required for every step (command, exit code, hash, duration, time) enumerated? [Completeness, Spec §FR-002]
- [x] CHK003 - Is the omission of Debug tests stated as an owner decision with an explicit manifest note? [Completeness, Spec §FR-004]
- [x] CHK004 - Are the minimum smoke commands for CLI, MCP server and studio listed? [Completeness, Spec §FR-005]
- [x] CHK005 - Is "evidence" for a feature ID defined, including what does not count? [Completeness, Spec §Clarifications]

## Requirement Clarity

- [x] CHK006 - Is "violation" defined precisely (non-loopback remote, non-loopback listener, non-loopback UDP bind)? [Clarity, Spec §FR-006]
- [x] CHK007 - Is the observer sampling period quantified? [Clarity, Spec §Clarifications]
- [x] CHK008 - Are default and release modes of the mapping check distinguished with exact failure conditions? [Clarity, Spec §FR-009]
- [x] CHK009 - Is "clean" defined as every step passed, with no partial-credit verdict? [Clarity, Spec §FR-003]

## Requirement Consistency

- [x] CHK010 - Is the 165-ID range consistent between spec, success criteria and data model? [Consistency, Spec §SC-004]
- [x] CHK011 - Do the build-tree MCP and offscreen-plugin origins in the edge cases agree with the "packaged programs" wording in User Story 2? [Consistency, Spec §Edge Cases]
- [x] CHK012 - Is the evidence location for this feature consistent with the existing gate evidence layout? [Consistency, Spec §FR-011]

## Acceptance Criteria Quality

- [x] CHK013 - Can "zero outbound connections" be objectively measured from recorded data? [Measurability, Spec §SC-002]
- [x] CHK014 - Is the self-test's seeded positive control defined so that it needs no off-machine traffic? [Measurability, Spec §SC-003]
- [x] CHK015 - Is the time budget for default tests quantified? [Measurability, Spec §SC-005]

## Scenario and Edge Case Coverage

- [x] CHK016 - Are failure semantics after a failing step (skipped, never passed) specified? [Coverage, Exception Flow, Spec §FR-003]
- [x] CHK017 - Is behaviour specified when the connection tables cannot be read? [Edge Case, Spec §User Story 2]
- [x] CHK018 - Are inherited provider keys and proxy variables addressed, with values never logged? [Coverage, Security, Spec §FR-007]
- [x] CHK019 - Is the known sampling blind spot documented rather than hidden? [Edge Case, Spec §Edge Cases]
- [x] CHK020 - Are batch-gate evidence paths shared by several IDs addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK021 - Is cleanup of the temporary package directory specified, including a keep option? [Coverage, Spec §Clarifications]

## Non-Functional, Dependencies and Constraints

- [x] CHK022 - Is the no-administrator, no-firewall constraint explicit? [Constraint, Spec §FR-008]
- [x] CHK023 - Is it explicit that no new third-party dependency or package-content change is introduced? [Dependency, Spec §Non-goals]
- [x] CHK024 - Is it explicit that the tool never writes the ledger, owner review or CI configuration? [Constraint, Spec §Non-goals]
- [x] CHK025 - Is the assumption that the MCP server is not packaged recorded and its evidence status stated? [Assumption, Spec §Assumptions]
- [x] CHK026 - Are track/chord/note lock invariants out of scope for this tooling feature, and is that stated or implied? [Gap]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; offline probe scope and its documented sampling limit, skipped-not-passed rule and evidence-map modes cross-checked.
