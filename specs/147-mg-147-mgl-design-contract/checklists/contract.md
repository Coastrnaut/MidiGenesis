# Contract Requirements Quality Checklist: MG-147 MGL design contract

**Purpose**: Unit tests for the requirements of the MGL v1 AST contract (schema fixtures, single canonical score, safety, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contract](../contracts/mgl-ast-v1.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not
mean implementation is complete. Depth: standard; audience: PR reviewer.

## Requirement Completeness

- [x] CHK001 - Is every roadmap statement family (song, tempo, key, meter, pickup, PPQ, section, harmony, theme, track/engine) mapped to a JSON field and a text form? [Completeness, Spec §FR-009, Contract §3]
- [x] CHK002 - Are required vs optional fields specified for every object type, including nested position, follow, register and harmony group objects? [Completeness, Contract §3]
- [x] CHK003 - Is the expected diagnostic code and JSON path specified for each invalid fixture class? [Completeness, Spec §SC-002]
- [x] CHK004 - Is the Qt-free core-only verification of the MGL module stated as a requirement with a named check? [Completeness, Spec §FR-012]

## Requirement Clarity

- [x] CHK005 - Is "canonical dump" defined precisely enough (key order, omitted optionals, number/duration notation, indentation, trailing newline) to make byte-identity testable? [Clarity, Spec §FR-004, Plan Design Notes]
- [x] CHK006 - Is the duration value formula, including dots and tuplet shorthands, unambiguous? [Clarity, Contract §2]
- [x] CHK007 - Is the pitch octave convention (C4 = 60) and accidental set stated explicitly? [Clarity, Research R-147-5]
- [x] CHK008 - Is the channel numbering (1..16 in MGL vs 0..15 in the score) explicitly documented to avoid off-by-one ambiguity? [Clarity, Contract §3]

## Requirement Consistency

- [x] CHK009 - Are schema-level rules clearly separated from semantic range rules (MG-150) without overlap or gaps? [Consistency, Spec Assumptions, Contract §3]
- [x] CHK010 - Are resource caps identical across spec, clarifications, plan and contract? [Consistency, Spec §FR-011, Contract §4]
- [x] CHK011 - Do enumeration value sets match between contract and data model? [Consistency]

## Acceptance Criteria Quality

- [x] CHK012 - Can "no second competing canonical score model" be objectively verified from the stated compile-time and conformance checks? [Measurability, Spec Clarifications Q5, §SC-005]
- [x] CHK013 - Is the multi-error criterion (≥5 diagnostics for ≥5 errors) quantified and deterministic in order? [Measurability, Spec §SC-003, §FR-006]

## Scenario & Edge Case Coverage

- [x] CHK014 - Are not-an-object, empty, null-optional, unsupported-version and duplicate-key cases each covered by a requirement? [Coverage, Spec Edge Cases]
- [x] CHK015 - Are oversize, over-deep and too-many-elements documents covered with distinct codes? [Coverage, Contract §5]
- [x] CHK016 - Is behaviour on reaching the diagnostic cap specified? [Edge Case, Contract §4]

## Non-Functional: Security, Offline, Locks, Licensing

- [x] CHK017 - Does the contract exclude expressions, includes, paths, URLs, shell and network constructs, and is the identifier alphabet shown to exclude their syntax? [Security, Spec §FR-008, Contract §6]
- [x] CHK018 - Is it stated that the MGL module performs no network or filesystem access (offline default preserved)? [Security, Plan Constraints]
- [x] CHK019 - Are lock invariants (locked notes/chords/tracks) explicitly deferred to the patch/compiler features with a named owner feature, rather than silently omitted? [Gap, autocreator §2]
- [x] CHK020 - Is it documented that no third-party grammar, schema validator or dependency is introduced (license unchanged)? [Dependency, Research R-147-2]

## Evidence & Regression

- [x] CHK021 - Is the red-phase evidence location and the Debug/Release/core regression requirement stated? [Traceability, Constitution V, Spec §SC-006]
- [x] CHK022 - Is the versioning/migration responsibility (refuse now, migrate in MG-156) unambiguous? [Clarity, Contract §7]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
