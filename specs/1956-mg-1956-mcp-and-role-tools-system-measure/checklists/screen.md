# Screen Requirements Quality Checklist: MG-1956

**Purpose**: Requirements quality for domain table fidelity, combination design, collision reporting and determinism
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Note: `[x]` means the reviewer judged the requirement text adequate, not that code is done.

## Domain table fidelity

- [x] CHK001 - Is every row of the section 9 table mapped to exactly one requirement? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the boundary between "width <= 128" and "wider" stated as a value count with an example? [Clarity, Spec §Edge Cases]
- [x] CHK003 - Is "declared step" defined by a schema field? [Clarity, Spec §Assumptions]
- [x] CHK004 - Is the placement of the 16 evenly spaced points defined numerically? [Clarity, Spec §Clarifications]
- [x] CHK005 - Is the seeded point draw (source, uniqueness, shortfall) specified? [Clarity, Spec §Clarifications]
- [x] CHK006 - Is "a seed parameter" defined, and are declared and control ranges required to be disjoint? [Clarity, Spec §Assumptions, §US1-5]
- [x] CHK007 - Are uncovered kinds (text, list, object, unbounded numbers) and their handling for required vs optional parameters specified? [Coverage, Spec §US1-6, research R4]
- [x] CHK008 - Is the handling of a default outside the range or off the step specified? [Edge Case, Spec §Edge Cases]
- [x] CHK009 - Is the precedence between an enum and a range on one parameter stated? [Consistency, Spec §Edge Cases]
- [x] CHK010 - Is the domain source (the role-offered strict schema, not the full registry schema) stated? [Scope, Spec §Assumptions, research R1]

## Combination design

- [x] CHK011 - Is the 100,000 threshold stated as inclusive on the product side? [Clarity, Spec §US2-1, SC-002]
- [x] CHK012 - Is the pairwise coverage property defined (every value pair of every two parameters at least once)? [Clarity, Spec §FR-004]
- [x] CHK013 - Is the report content for the design (mode, size, full product size) required? [Completeness, Spec §FR-003]
- [x] CHK014 - Is the treatment of "absent" for optional parameters in both modes stated? [Consistency, Spec §Clarifications]
- [x] CHK015 - Is the case of a tool with no parameters defined? [Edge Case, Spec §Edge Cases]

## Collision reporting

- [x] CHK016 - Is "never suppress" made testable (no cap, merge or drop; N of N)? [Measurability, Spec §FR-006, SC-003]
- [x] CHK017 - Are failed tool calls required in the report and excluded from a pass? [Coverage, Spec §US3-3, FR-007]
- [x] CHK018 - Is the counting of collisions for tools without a seed parameter defined? [Clarity, Spec §Clarifications]
- [x] CHK019 - Is the verdict rule stated with both ranges and failed calls? [Clarity, Spec §FR-007]
- [x] CHK020 - Is the report statement limiting a pass to the caller's check documented? [Completeness, contracts/domain-screen.md]

## Determinism, boundaries and dependencies

- [x] CHK021 - Is reproducibility tied to a recorded screen seed with a byte-identical criterion? [Measurability, Spec §FR-008, SC-004]
- [x] CHK022 - Are offline, no-provider and no-workspace-write constraints stated? [Non-Functional, Spec §FR-005, plan]
- [x] CHK023 - Is the dependency on the research-owned 9c matcher and reference list R documented with the exact ask? [Dependency, research R5, Spec §Assumptions]
- [x] CHK024 - Is the planted fault (first-only screen) named with its expected report line? [Measurability, Spec §FR-009, quickstart]
- [x] CHK025 - Is a performance bound stated for the largest full product? [Non-Functional, plan Technical Context]
- [x] CHK026 - Is it stated that no CLI command, MCP tool or schema literal is added? [Scope, Spec §Assumptions, plan]
