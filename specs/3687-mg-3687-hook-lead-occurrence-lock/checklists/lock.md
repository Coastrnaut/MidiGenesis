# Lock Requirements Checklist: MG-3687 hook and lead occurrence lock

**Purpose**: test the requirements of the occurrence lock before implementation.
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality met. Items were reviewed autonomously against
spec.md, plan.md and contracts/lock.md under the lead's standing rule. `/speckit-implement` reads these markers and does
not change them.

## Requirement Completeness

- [x] CHK001 Are the lock's fields fully named, including the id scheme, sidecar hash, lead, hooks and anchors link? [Completeness, Spec §FR-001, Contract]
- [x] CHK002 Is every refusal code named and given a trigger? The codes are invalid, stale, occurrence_changed and untraced. [Completeness, Spec §FR-001/FR-002/FR-004, Contract]
- [x] CHK003 Are the exit codes defined for both subcommands? [Completeness, Spec §FR-003, Contract]
- [x] CHK004 Is the review plan field defined, with its pin and with what happens on a pin mismatch? [Completeness, Spec §FR-004, Edge Cases, Plan R7]

## Requirement Clarity

- [x] CHK005 Is "would change a locked occurrence" defined in the terms of the join? The rule is any join occurrence whose `logical_before` is locked. [Clarity, Spec §FR-002, Clarifications]
- [x] CHK006 Is the lead lane defined in the sidecar's notation (the track name), not as a new notation? [Clarity, Clarifications]
- [x] CHK007 Is "before scoring" pinned to a point in the review flow? [Clarity, Spec §FR-004, Plan R8]

## Requirement Consistency

- [x] CHK008 Do the occurrence ids reuse MG-3677 `mg.occurrence.id/1`, and does the anchors link reuse MG-3607 `mg.chart.identity-anchors/1`, with no third notation? [Consistency, Spec §FR-001, Plan R1]
- [x] CHK009 Are the stale rule in FR-002, the join chain in Plan R3 and the contract the same? [Consistency]
- [x] CHK010 Is the hook-lane rule the same in FR-001, Plan R4 and the contract? [Consistency]

## Scenario and Edge Coverage

- [x] CHK011 Are the pass cases specified: an unlocked occurrence in the lead lane, an unlocked lane, an unchanged step with no trace? [Coverage, Spec §US2, Edge Cases]
- [x] CHK012 Are multi-step candidates covered: bundles, cached steps, lane replaces and alternatives? [Coverage, Spec §FR-004, Plan R3/R8]
- [x] CHK013 Is a step that changed the chart without a trace covered, so it is refused rather than passed? [Edge Case, Spec §Edge Cases, FR-004]
- [x] CHK014 Are added notes in the lead lane explicitly out of the lock's reach? [Edge Case, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK015 Can each refusal code and each pass case be shown by a planted case? [Measurability, Spec §SC-001]
- [x] CHK016 Is determinism measurable as byte-identical output? [Measurability, Spec §SC-003]

## Non-Functional and Guard Rails

- [x] CHK017 Is the feature opt-in, with "nothing changes without a lock" stated as testable? [Spec §FR-005, SC-002]
- [x] CHK018 Is it stated that no rule function, rule constant or score changes, so no number Music uses moves? [Plan R6, Spec §FR-005]
- [x] CHK019 Are the Qt-free, offline and deterministic constraints stated? [Spec §FR-006, Plan Constitution Check]
- [x] CHK020 Is the thin-wrapper rule stated: no hashing in Python, and the pin checked through the existing helper? [Spec §FR-006, Plan R7]

## Dependencies and Assumptions

- [x] CHK021 Are the dependencies on MG-3677 (sidecar, lineage, join), MG-3649 (trace) and MG-3607 (anchors) documented? [Dependency, Plan Technical Context]
- [x] CHK022 Is the assumption about the base sidecar (the runner's export with its credit) documented, together with its failure mode? [Assumption, Spec §Assumptions, Plan R9]

## Backfill review (2026-12-18, research and data model)

- [x] CHK023 Is every design decision and clarification recorded with its rationale and the rejected alternative? [Traceability, research.md]
- [x] CHK024 Are the lock, join chain, lock check, plan pin and runner refusal each defined with their rules? [Completeness, data-model.md, Spec §FR-001..§FR-004]
- [x] CHK025 Is the code vocabulary the same in spec, contract and data model, with `chart.lock.untraced` marked runner-only? [Consistency, Spec §FR-002, §FR-004, contracts/lock.md]
- [x] CHK026 Is the `kind` field of a changed occurrence defined, with added notes excluded? [Clarity, Plan R2, data-model.md]
- [x] CHK027 Is the opt-in rule (no pin, nothing changes) carried into the data model? [Consistency, Spec §FR-005]

Fixed during the backfill review: CHK026 (the data model named `kind` without its values; now listed from R2).
