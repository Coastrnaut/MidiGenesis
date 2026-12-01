# Context Minimization Requirements Checklist: MG-488

**Purpose**: Unit tests for the requirements of scoped provider context and the raw-media refusal (reviewer gate)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the lead judged the requirement-quality criterion satisfied. Defaults (no interactive answers): standard depth, PR reviewer, with the focus on privacy and determinism.

## Requirement Completeness

- [ ] CHK001 Is every element a scoped context may contain enumerated, so that anything else is excluded by definition? [Completeness, Spec §FR-001]
- [ ] CHK002 Are all error codes for invalid scopes listed? [Completeness, Spec §Edge Cases, data-model]
- [ ] CHK003 Are all reported counts (shared, locked, withheld, truncated) defined? [Completeness, Spec §FR-006]
- [ ] CHK004 Are all raw-media forms that are refused enumerated? [Completeness, Clarifications Q3]

## Requirement Clarity

- [ ] CHK005 Is the bar convention (0-based, start-tick membership, "0 = to the end") stated unambiguously? [Clarity, Spec §Assumptions]
- [ ] CHK006 Is it clear how locks outside the selection are represented (references only)? [Clarity, Clarifications Q1]
- [ ] CHK007 Is "summary" for wider context defined by exact fields that contain no notes? [Clarity, Spec §FR-004]

## Requirement Consistency

- [ ] CHK008 Are the title and track-name toggles consistent with MG-179 and the payload inspector (MG-487)? [Consistency, Spec §FR-003, §FR-007]
- [ ] CHK009 Is private material excluded consistently from notes, lock references and wider summaries? [Consistency, Spec §FR-002]
- [ ] CHK010 Is the raw-media refusal consistent with the other local refusals (kind, not retryable, nothing sent)? [Consistency, Clarifications Q4]

## Scenario and Edge Case Coverage

- [ ] CHK011 Are selected-and-private, locked-and-private and whole-song private regions covered? [Coverage, Spec §US2]
- [ ] CHK012 Are out-of-range selections and the note cap covered with deterministic outcomes? [Edge Case, Spec §Edge Cases]
- [ ] CHK013 Are false positives (chord symbols, meters, digests) addressed for the raw-media guard? [Edge Case, Spec §US4 AC2]

## Non-Functional

- [ ] CHK014 Is determinism (byte-identical output) stated as measurable? [Measurability, Spec §SC-004]
- [ ] CHK015 Is the Qt-free, I/O-free requirement stated? [Architecture, Spec §NFR-001]
- [ ] CHK016 Is backward compatibility for clean requests stated? [Regression, Spec §NFR-002]
- [ ] CHK017 Are the fixtures required to be synthetic (no copied music)? [Evidence, Gap]

## Dependencies and Assumptions

- [ ] CHK018 Is the deferral of the private-region UI and of automatic per-role scoping recorded? [Assumption, Spec §Non-goals]
- [ ] CHK019 Is the divergence from MG-485 recorded? [Dependency, Spec header]

## Notes

- `/speckit-implement` reads checklist state but does not change the markers.
