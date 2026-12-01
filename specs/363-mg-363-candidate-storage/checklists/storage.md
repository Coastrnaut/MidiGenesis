# Storage Requirements Quality Checklist: MG-363 Candidate storage

**Purpose**: Reviewer-owned unit tests for the candidate storage requirements (persistence, integrity, transcript independence, approval, privacy).
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement quality satisfied; generated items are left unchecked for the lead.

## Requirement Completeness

- [x] CHK001 - Are all fields of the candidate record enumerated, including what must never be stored? [Completeness, Spec §FR-003]
- [x] CHK002 - Is the order of writes (draft version, then record transaction) and the crash window between them specified? [Completeness, Clarifications]
- [x] CHK003 - Are both entry paths (accepted ingestion result, verified staged proposal) covered? [Completeness, Spec §FR-001]
- [x] CHK004 - Is the evaluation content (counts, footprint, metric set) defined, including unknown values? [Completeness, Spec §FR-010]

## Requirement Clarity

- [x] CHK005 - Is "available" defined as listable, loadable with verified hashes and approvable after reopen? [Clarity, Spec §US2]
- [x] CHK006 - Is idempotency keyed precisely (task, base revision, result hash)? [Clarity, Spec §FR-009]
- [x] CHK007 - Is "integrity error" specified for each stored part (record, patch, score)? [Clarity, Spec §FR-006]

## Requirement Consistency

- [x] CHK008 - Do approval requirements match MG-329 (person only, base token, hash equality)? [Consistency, Spec §FR-008]
- [x] CHK009 - Is the result hash rule identical to MG-362? [Consistency, Spec §FR-004]
- [x] CHK010 - Is "no migration" consistent with the chosen record location? [Consistency, Spec §FR-011, Assumptions]

## Acceptance Criteria Quality

- [x] CHK011 - Is "transcript retention zero" made testable (settings disabled, zero transcript rows)? [Measurability, Spec §SC-001]
- [x] CHK012 - Are stale-approval and current-approval outcomes both measurable? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK013 - Are read-only workspaces, storage failures and orphaned draft versions addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK014 - Is the duplicate-store case addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK015 - Are rejected candidates' retention and deletion explicitly out of scope? [Scope, Assumptions]

## Non-Functional, Privacy and Evidence

- [x] CHK016 - Is it explicit that no prompt, transcript, credential or path is stored? [Privacy, Spec §FR-003]
- [x] CHK017 - Are symbolic metrics labelled as measures, not quality? [Evidence, Spec §FR-010]
- [x] CHK018 - Is durability on real storage (not only the in-memory reference store) required by a test? [Durability, Gap]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; layered ingestion with whole-run quarantine, hash-verified candidate records, read-set invalidation, rebase-or-conflict and edit sync cross-checked against tests.
