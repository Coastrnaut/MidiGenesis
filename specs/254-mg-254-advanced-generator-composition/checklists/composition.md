# Generator Composition Requirements Checklist: MG-254 Advanced generator composition

**Purpose**: Release-gate review of requirement quality for pipeline order, provenance, typed compatibility, locks and bounded failure
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md)

**Ownership**: Reviewer-owned (lead). `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the implementation is complete. `/speckit-implement` reads this state but never changes it.

## Requirement Completeness

- [x] CHK001 - Are all five material families (motif, harmony, rhythm, arrangement, expression) mapped to named operations with their arguments? [Completeness, Spec §FR-002]
- [x] CHK002 - Are the provenance fields required for every stage kind (generate vs transform/follow/merge) enumerated? [Completeness, Spec §FR-006]
- [x] CHK003 - Is the whole-result fingerprint definition specified so it can be recomputed independently? [Completeness, Plan §Design]
- [x] CHK004 - Are every `pipeline.*` error codes listed with the condition that triggers each? [Completeness, Spec §FR-009, Plan §Design]

## Requirement Clarity

- [x] CHK005 - Are the time semantics of retrograde, augmentation and diminution defined exactly relative to the region? [Clarity, Spec §Clarifications]
- [x] CHK006 - Is the follow operation's onset selection, duration and pitch choice defined without ambiguity, including the no-harmony fallback? [Clarity, Spec §Clarifications]
- [x] CHK007 - Is "typed compatibility" defined as a closed table of operation x layer type? [Clarity, Spec §FR-003]
- [x] CHK008 - Is the seed-stream naming rule precise enough to predict which layers change when a stage is added? [Clarity, Spec §FR-005]

## Requirement Consistency

- [x] CHK009 - Is "fail rather than clamp" (pitch out of range) consistent with the explicit clamp_range transform and the inverse identities claimed? [Consistency, Research §Decision 4]
- [x] CHK010 - Are the region-clipping rules on apply consistent between the spec clarifications, FR-008 and the contract? [Consistency, Spec §FR-008]
- [x] CHK011 - Are the bounds in FR-007 consistent with the data model field ranges? [Consistency, Data model]

## Acceptance Criteria Quality

- [x] CHK012 - Is each composition property in the plan stated as an exact (byte or note-list) equality rather than a tolerance? [Measurability, Plan §Oracles]
- [x] CHK013 - Is the minimum number of negative fixtures and their expected codes stated measurably? [Measurability, Spec §SC-003]
- [x] CHK014 - Is "independent re-run" of a generate stage defined so that the oracle does not reuse the pipeline code path? [Measurability, Spec §SC-001]

## Scenario and Edge Case Coverage

- [x] CHK015 - Are empty layers (strategy returns no notes) and empty pitch sources covered by explicit requirements? [Edge Case, Spec §Edge Cases]
- [x] CHK016 - Is partial failure during apply (second output fails) specified as a full rollback? [Recovery, Spec §US3]
- [x] CHK017 - Are disabled strategies and role mismatch addressed as distinct errors? [Coverage, Spec §US4]
- [x] CHK018 - Is applying to a region beyond the current composition length specified? [Edge Case, Spec §Edge Cases]

## Locks, Offline Default and Constraints

- [x] CHK019 - Do the lock requirements cover track locks, note locks, chord and section immutability during apply? [Coverage, Spec §FR-008, Constitution IV]
- [x] CHK020 - Is it explicit that pipelines are data only (no code loading) and run fully offline with no network or provider access? [Constitution II/III, Plan §Constitution Check]
- [x] CHK021 - Is it stated that no new third-party dependency or license obligation is introduced? [Dependency, Plan §Technical Context]
- [x] CHK022 - Are research lineage claims limited to existing register entries with no perceptual or quality claims? [Provenance, Research §Sources]

## Evidence and Regression Coverage

- [x] CHK023 - Is preservation of the 292 strategies, catalog fixtures, MCP goldens and the 118 baseline stated as a requirement with a regression test named? [Regression, Spec §FR-011, Plan §Technical Context]
- [x] CHK024 - Is the core-only (Qt-free) proof required for the pipeline tests? [Coverage, Plan §Summary]
- [x] CHK025 - Is the red-phase evidence requirement (tests fail before implementation) stated? [Constitution V, Plan §Constitution Check]

## Notes

- Generated autonomously with defaults: audience lead reviewer, depth release gate, focus order/provenance/bounds/locks.
- All items left unchecked for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; spot-checked typed pipeline stages with per-stage seeded streams and lock-aware transactional apply, the discovery lab's deterministic enumeration with honest unsuccessful cycles kept, and the Generators dock (preview identical to apply, one undo step, accessible names and keyboard shortcuts on every control).
