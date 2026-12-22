# Routes Requirements Quality Checklist: context section routes (MG-3852)

**Purpose**: Unit tests for the requirements of the three routes (CLI, MCP, studio) to the chosen context section
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer found the requirements-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Are the option names and value ranges defined for each of the three routes? [Completeness, Spec §FR-001, §FR-003, §FR-004]
- [x] CHK002 - Is the report content (section and window) specified for each route, and when it is present? [Completeness, Spec §FR-002, §FR-003, Clarifications]
- [x] CHK003 - Are the documentation and generated references that must list the new flag, argument and controls named? [Completeness, Spec §FR-008]
- [x] CHK004 - Is the studio controls' enabled state defined for provider engines, a running job and read-only projects? [Completeness, Spec §FR-009, Edge Cases]

## Requirement Clarity

- [x] CHK005 - Is "the section" defined unambiguously (1-based position, not a name) on every route? [Clarity, Clarifications]
- [x] CHK006 - Is "refused the way the library refuses" made concrete as the two codes plus their messages and "nothing written"? [Clarity, Spec §FR-005]
- [x] CHK007 - Is the exit status of a CLI refusal specified? [Clarity, contracts/context-section-routes.md]
- [x] CHK008 - Is it clear which engine path the agent tool uses with and without the new arguments? [Clarity, Clarifications, plan Complexity Tracking]

## Requirement Consistency

- [x] CHK009 - Do the refusal rules agree across the CLI, MCP and studio stories and the library spec (MG-2208)? [Consistency, Spec §US1-3]
- [x] CHK010 - Are the studio mnemonics stated so that they clash with no mnemonic of the panel and avoid Alt+D, Alt+V and Alt+U? [Consistency, research R3]
- [x] CHK011 - Is the handling of section 0 consistent between the routes (refused vs "none")? [Consistency, Edge Cases]

## Acceptance Criteria Quality

- [x] CHK012 - Is "the same result as the library" measurable (same notes for one fixture on every route)? [Measurability, Spec §SC-001]
- [x] CHK013 - Are the refusal cases counted per route and code (6 of 6)? [Measurability, Spec §SC-002]
- [x] CHK014 - Is a planted fault named that the tests must catch? [Measurability, Spec §SC-005]

## Scenario and Edge Case Coverage

- [x] CHK015 - Are the no-option cases covered for each route as byte-identical to before? [Coverage, Spec §FR-006, US1-3]
- [x] CHK016 - Are the context arm without a section and an empty chosen section (declared fallback, not refusal) covered? [Edge Case, Edge Cases]
- [x] CHK017 - Are locked tracks and sections covered on the agent route's new path? [Coverage, Assumptions, research R2]

## Non-Functional Requirements

- [x] CHK018 - Are accessible names, descriptions, buddies, tab order and a keyboard-only route required for both studio controls? [Accessibility, Spec §FR-007, §SC-004]
- [x] CHK019 - Is it stated that no route calls a provider, resends a request or switches engine silently? [Privacy/Offline, Assumptions, Clarifications]
- [x] CHK020 - Is the Qt-free core constraint stated for the library-side changes? [Constraint, Assumptions, plan]

## Dependencies, Assumptions and Evidence

- [x] CHK021 - Is the dependency on MG-2208's library behaviour stated as fixed? [Dependency, Assumptions]
- [x] CHK022 - Are the tests and their CTest names that serve as evidence named? [Traceability, quickstart.md]
- [x] CHK023 - Are the goldens that are allowed to change named, with every other golden required unchanged? [Traceability, research R5, Spec §SC-003]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
