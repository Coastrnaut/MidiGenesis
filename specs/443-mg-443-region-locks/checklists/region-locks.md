# Requirements Quality Checklist: MG-443 Region locks

**Purpose**: Reviewer audit of the MG-443 requirements (person-only durable lock changes, exact bounds for every AI path, regression, lock/revision invariants, offline, keyboard access, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is done. Generated items are left unchecked for the lead (autonomous run: depth standard, audience
reviewer).

## Requirement Completeness

- [x] CHK001 Are all fields of a region lock (range, tracks, kinds, reason, scope, id) specified with limits? [Completeness, Spec §FR-001, data-model]
- [x] CHK002 Is protected material defined for each kind (notes, controller events, chords)? [Completeness, Spec §FR-003]
- [x] CHK003 Are all change paths that must respect locks enumerated (person in a workspace, agents, workbench, composer session, MCP assistant, arrangement features)? [Completeness, Spec §FR-004]
- [x] CHK004 Is durability specified for workspace reopen, history/restore and song files? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK005 Are the bounds stated as half-open with an exact rule for notes that sound across a boundary? [Clarity, Spec §FR-003, §Edge Cases]
- [x] CHK006 Is "only the person" defined in terms of who may commit a lock change and how it is classified? [Clarity, Spec §Clarifications]
- [x] CHK007 Is the id allocation rule unambiguous? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK008 Do region locks and the existing per-item locks follow the same exemption rule on removal? [Consistency, Spec §Clarifications]
- [x] CHK009 Is the "songs without region locks keep identical bytes and hashes" requirement consistent with storing locks in the song? [Consistency, Spec §FR-006, §Assumptions]
- [x] CHK010 Is the legacy-mode limitation stated consistently in Clarifications and Assumptions? [Consistency]

## Acceptance Criteria Quality

- [x] CHK011 Is the boundary matrix in SC-001 complete enough to falsify an off-by-one implementation? [Measurability, Spec §SC-001]
- [x] CHK012 Are refused vs accepted outcomes measurable for each AI path? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [x] CHK013 Are overlapping locks, removed tracks, malformed data and limits covered? [Edge Case, Spec §Edge Cases]
- [x] CHK014 Is the recovery path for malformed stored data defined (fail closed, repair by the person)? [Recovery, Spec §Clarifications]
- [x] CHK015 Is a lock changed (not removed) in the same version as material changes addressed? [Coverage, Gap]

## Non-Functional Requirements

- [x] CHK016 Is the no-network requirement explicit? [Security, Spec §FR-008]
- [x] CHK017 Are keyboard access, accessible names and non-colour cues required for the lock list and refusals? [Accessibility, Spec §FR-007]
- [x] CHK018 Is the reason text bounded and free of control characters (privacy/safety of stored text)? [Security, Spec §FR-001]

## Dependencies and Assumptions

- [x] CHK019 Is the decision to leave tempo/metre unprotected documented as a limitation? [Assumption, Spec §Assumptions]
- [x] CHK020 Is regression of existing lock behaviour (track/note/chord/section) required? [Dependency, Spec §Dependency and data ownership]

## Notes

- Gap found for CHK015 and resolved in data-model.md: a changed lock (same id, new range/kinds/reason) changes its summary key, so the old key is exempt in that version; the new lock is enforced from the next version, matching how per-item locks behave.
- `/speckit-implement` reads checklist state but does not modify markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; non-overwriting templates, shared region-lock check, read-only overlay and comparison and the large-fixture phase gate cross-checked against tests.
