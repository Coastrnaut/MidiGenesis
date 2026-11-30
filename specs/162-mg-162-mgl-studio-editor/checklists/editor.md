# Editor Requirements Quality Checklist: MG-162 MGL studio editor

**Purpose**: Reviewer-owned audit of requirement completeness, clarity and testability (depth: standard; audience: lead reviewer)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean implementation is done.
`/speckit-implement` reads checklist state but does not modify markers.

## Requirement Completeness

- [x] CHK001 - Are the editor's actions (check, format, preview, apply, completion) and the state each requires specified? [Completeness, Spec §FR-001, §Clarifications]
- [x] CHK002 - Is the source and ordering of diagnostics (parse, validation, preview) and their cap specified? [Completeness, Spec §FR-002, §Clarifications]
- [x] CHK003 - Are all completion contexts and the names offered in each documented? [Completeness, Spec §FR-005, data-model]
- [x] CHK004 - Are highlighting categories and multi-line comment behaviour specified? [Completeness, Spec §FR-004, §Clarifications]

## Requirement Clarity

- [x] CHK005 - Is "stale preview" defined by an objective comparison rather than by time? [Clarity, Spec §FR-010]
- [x] CHK006 - Is the rule deciding when Apply compiles over the open composition (locks present) unambiguous? [Clarity, Spec §FR-009]
- [x] CHK007 - Is "one undoable step" defined in terms of exact composition equality after undo/redo? [Clarity, Spec §FR-008]

## Requirement Consistency

- [x] CHK008 - Are editor diagnostics required to be identical to the command line's for the same input? [Consistency, Spec §FR-002]
- [x] CHK009 - Are lock semantics consistent with the MG-157 compiler base rules and MG-159 transactions? [Consistency, Spec §FR-009]
- [x] CHK010 - Is the debounce behaviour consistent with "no automatic apply while typing"? [Consistency, Spec §Non-goals]

## Acceptance Criteria Quality

- [x] CHK011 - Can "valid/invalid edits and undo" be verified by named automated studio tests with exact comparisons? [Measurability, Spec §SC-001]
- [x] CHK012 - Is SC-002 (refusals leave the composition identical) measurable for each refusal class? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [x] CHK013 - Are empty, comment-only, oversized and JSON inputs addressed? [Coverage, Spec §Edge Cases]
- [x] CHK014 - Is behaviour defined when undo is used after the plan text changed again? [Edge Case, Spec §Edge Cases]
- [x] CHK015 - Is the format action's behaviour on invalid plans specified? [Exception Flow, Spec §FR-006]
- [x] CHK016 - Is behaviour defined for applying over a composition with locks whose time map differs from the plan? [Edge Case, Gap]

## Non-Functional Requirements

- [x] CHK017 - Are accessible names required for every interactive control of the panel? [Accessibility, Spec §FR-011]
- [x] CHK018 - Is the offline default stated (no network or model calls from the editor)? [Security, Spec §Non-goals]
- [x] CHK019 - Is a responsiveness target given for checking large plans? [Performance, plan §Technical Context]

## Dependencies, Licensing and Evidence

- [x] CHK020 - Is the boundary "language logic in the Qt-free core" stated with its regression gate? [Dependency, Spec §FR-011, §SC-004]
- [x] CHK021 - Are new third-party dependencies excluded and the license constraint (MIT) preserved? [Assumption, research]
- [x] CHK022 - Are evidence expectations (red phase, Debug/Release/core gates with raw logs) defined? [Traceability, plan]
- [x] CHK023 - Are historical studio behaviours and tests required to remain unchanged? [Regression, Spec §FR-012]
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; spot-checked the stale-preview refusal, lock-aware apply through StudioDocument::apply, accessible names on every control, and that language logic stays in the Qt-free core.
