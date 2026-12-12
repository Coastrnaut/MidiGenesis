# Check Requirements Checklist: Mark seed-insensitive strategies

**Purpose**: Unit tests for the requirements of MG-1262 (measurement rule, describe line, lab report fields, planted defect)
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is implemented.

## Requirement Completeness

- [x] CHK001 - Are the compared seeds (1 and 2) and the comparison basis (identical notes) stated? [Completeness, Spec §FR-001]
- [x] CHK003 - Are all three outcomes (true, false, unknown) and their conditions defined? [Completeness, Spec §FR-001, Edge Cases]
- [x] CHK002 - Is the describe line's exact text and position specified? [Completeness, Spec §FR-002, Clarifications]
- [x] CHK004 - Are the lab report's JSON field and Markdown line specified, including the "none" form? [Completeness, Spec §FR-003, §FR-004]
- [x] CHK005 - Are the input contexts of both measurements named (catalog fixture for describe, cycle input with defaults for the lab)? [Completeness, Spec §FR-002, §FR-003, Clarifications]

## Requirement Clarity

- [x] CHK006 - Is the named seeded strategy (`contour_arch`) and the insensitive one (`catalan_contour`) fixed in the scenarios? [Clarity, Spec §US1, Assumptions]
- [x] CHK007 - Is the relation between the measured field and the declared MG-253 seed policy stated (both shown, not reconciled)? [Clarity, Edge Cases]
- [x] CHK008 - Is "generator describe" pinned to a concrete command, with the MCP tool explicitly out of scope? [Clarity, Assumptions]

## Requirement Consistency

- [x] CHK009 - Is the planted seed-blind strategy described the same way in US2 and the Clarifications? [Consistency]
- [x] CHK010 - Is FR-005 (no ranking change, reports regenerated) consistent with SC-004? [Consistency]

## Acceptance Criteria Quality

- [x] CHK011 - Does each story name its CTest (`cli.catalog_seed_sensitive`, `catalog.lab_seed_sensitive`)? [Measurability, Spec §US1, §US2]
- [x] CHK012 - Is the planted defect (always-true measurement) and its required detection stated? [Measurability, Spec §FR-006, SC-002]
- [x] CHK013 - Are the check's exit codes stated? [Measurability, Spec §FR-006]

## Scenario and Edge Case Coverage

- [x] CHK014 - Is a refusal with either seed covered (unknown)? [Edge Case]
- [x] CHK015 - Is a chance coincidence of seeds 1 and 2 addressed honestly (reported as measured)? [Edge Case]

## Dependencies and Assumptions

- [x] CHK016 - Is the reason for leaving MCP `generator.describe` unchanged recorded (pinned schema hash)? [Assumption, Research]
- [x] CHK017 - Is the cost bound of the lab measurement stated (two runs per strategy)? [Non-Functional, Clarifications]
