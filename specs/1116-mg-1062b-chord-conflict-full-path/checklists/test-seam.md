# Test Seam Requirements Checklist: Chord-conflict refusal proven through the full regeneration path (MG-1062b)

**Purpose**: Unit tests for the requirements of the test seam and the full-path fixture
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer found the requirements-quality criterion met; it does not mean the work is done.

## No product behaviour change

- [x] CHK001 Is it required that the existing two-input regeneration call behaves exactly as before for every input? [Completeness, Spec §FR-001, contracts/regenerate-region-registry.md]
- [x] CHK002 Are the existing callers whose results must stay byte-identical named? [Coverage, Spec §User Story 1 scenario 4]
- [x] CHK003 Is it stated that the built-in catalog gains no entry? [Completeness, Spec §FR-006, Plan §Constraints]
- [x] CHK004 Is the seam's refusal behaviour (unknown strategy, locks, context refusals, atomic commit) required to match the existing call? [Consistency, contracts/regenerate-region-registry.md]

## Nothing exposed to users

- [x] CHK005 Are all product entry points that must not reach the test strategy listed (studio, CLI, MCP, MGL, catalog listing)? [Coverage, Spec §FR-006, Edge Cases]
- [x] CHK006 Is the seam's status as an internal library call (no command, tool or setting) stated? [Clarity, Spec §Assumptions]

## Determinism of the fixture

- [x] CHK007 Are the test strategy's notes fully specified (pitch, onset, length, velocity) and independent of the seed? [Clarity, Spec §FR-002, data-model.md]
- [x] CHK008 Are fixture timing values (meter, ticks per bar, region ticks, last-beat tick) written down? [Completeness, Spec §Assumptions]
- [x] CHK009 Is the chord on the final beat and its tones stated so the expected refusal can be derived by hand? [Clarity, research.md R3]

## Refusal and unchanged-song proof

- [x] CHK010 Is the expected refusal identified by code and by required message content (chord name, register)? [Measurability, Spec §FR-003]
- [x] CHK011 Is "song unchanged" defined by two measurable equalities (event hash and project text)? [Measurability, Spec §FR-004]
- [x] CHK012 Is the motif option's state in the requests fixed? [Clarity, Spec §FR-003, Clarifications]

## Control case

- [x] CHK013 Is a control defined that differs from the conflict request only in the register? [Completeness, Spec §FR-005, User Story 1 scenario 3]
- [x] CHK014 Is the control's expected final pitch derivable from MG-1062's nearest-chord-tone rule (62)? [Consistency, Spec §FR-005, research.md R3]
- [x] CHK015 Is the risk that the context step removes the final note before the check addressed? [Edge Case, Spec §Edge Cases, research.md R2]

## Evidence and traceability

- [x] CHK016 Is the evidence log named? [Completeness, Spec §FR-007]
- [x] CHK017 Is the test that carries the cases named, and are regression tests listed? [Traceability, Spec §FR-008, Plan §Testing]
- [x] CHK018 Is the link to MG-1062's open item (T016) cited with its path? [Traceability, Spec §Input]
- [x] CHK019 Is it stated that the hand-chosen notes are not musical-quality evidence? [Assumption, Spec §Assumptions]
- [x] CHK020 Are Qt-free and offline constraints stated? [Constraint, Spec §Input, Plan §Constitution Check]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
