# Evidence Requirements Checklist: Common arm evidence envelope (MG-3679)

**Purpose**: Unit tests for the requirements of the arm envelope, study refusal, controls, pooling, reconciliation and
driver integration
**Created**: 2026-12-17
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is done. `/speckit-implement` reads checklist state but does not change markers.

## Requirement Completeness

- [x] CHK001 Are all nine label fields named, with the rule for each empty or `none`/`unknown` value? [Completeness, Spec §FR-002, Clarifications]
- [x] CHK002 Are every envelope field and its type listed in one place? [Completeness, data-model.md]
- [x] CHK003 Is the moment each driver writes the envelope specified, including paused and stopped runs? [Completeness, Spec §FR-001, Clarifications]
- [x] CHK004 Is the source of each experiment item's parent hash specified? [Gap, Spec §US1 AC2]
- [x] CHK005 Is the build identity (id and program sha256) defined for both drivers, including when the program file cannot be read? [Completeness, research.md R5]
- [x] CHK006 Are the refusal codes of the study check each tied to a requirement? [Completeness, Spec §FR-007, contracts/envelope.md]

## Requirement Clarity

- [x] CHK007 Is "hand edit" defined in a way that can be detected (a content hash over named bytes)? [Clarity, research.md R2]
- [x] CHK008 Is "override" defined precisely (closed schema, reserved key names at any level)? [Clarity, Spec Clarifications, research.md R3]
- [x] CHK009 Is "disagreement" of controls defined by an exact comparison (same kind, fixture and build; output hashes)? [Clarity, Spec §FR-008]
- [x] CHK010 Is "deterministic arm" defined by treatment type (morph, conformance) rather than left to judgement? [Clarity, Spec §FR-008]
- [x] CHK011 Is `study_eligible` defined by explicit conditions? [Clarity, data-model.md]

## Requirement Consistency

- [x] CHK012 Do the refusal codes agree between spec, data model and contract? [Consistency]
- [x] CHK013 Is the treatment of the factory run (gen, conformance by purpose) consistent with the factory's existing purposes? [Consistency, Spec §Meaning of arm]
- [x] CHK014 Do the controls rules for generation (optional, descriptive) agree between FR-008, the clarifications and research R4? [Consistency]

## Acceptance Criteria Quality

- [x] CHK015 Does each user story have Given/When/Then scenarios with named codes or counts? [Acceptance Criteria, Spec §US1-US3]
- [x] CHK016 Are success criteria counted (cells listed once, 0 sends, 100% of named planted faults, 0 extra attempts)? [Measurability, Spec §SC-001..004]
- [x] CHK017 Are the tests that give the evidence named, with the fixtures they use? [Traceability, plan.md, quickstart.md]

## Scenario and Edge Case Coverage

- [x] CHK018 Are reconciliation failures (unknown cell, double outcome, alias to a non-delivered cell) covered? [Edge Case, Spec §Edge Cases]
- [x] CHK019 Is pooling of two labels of one treatment covered as well as two treatments? [Coverage, Spec §FR-005]
- [x] CHK020 Is a study plan refused before anything is sent or written? [Exception Flow, Spec §US2 AC1, SC-002]
- [x] CHK021 Is a resumed arm (envelope replaced, open to complete) covered? [Recovery, Spec Clarifications, data-model.md]

## Non-Functional, Privacy and Constraints

- [x] CHK022 Does the spec state that the envelope holds hashes and facts only (no prompt text, replies, credentials, paths or user names)? [Privacy, Gap]
- [x] CHK023 Are the Qt-free core and the "Python stays a short script" constraints stated? [Constraint, Spec §Assumptions, plan.md]
- [x] CHK024 Is it stated that the envelope never changes a score or verdict of the drivers and never resends? [Constraint, Spec §Assumptions]
