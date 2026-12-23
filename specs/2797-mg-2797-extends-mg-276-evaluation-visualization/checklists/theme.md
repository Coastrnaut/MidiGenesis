# Theme Colours Checklist: Evaluation dock plots follow the studio theme (MG-2797)

**Purpose**: Requirements quality for theme colours, contrast and light-theme unchanged output
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement text satisfactory; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 Are background, frame, heatmap scale and both curve colours each specified for the dark case? [Completeness, Spec §FR-001, §FR-003, §FR-004]
- [x] CHK002 Is the empty-song plot covered for the dark theme? [Completeness, Spec §US1 AS4]
- [x] CHK003 Is the high-contrast theme named and placed on one side of the light/dark split? [Completeness, Spec §FR-002]

## Requirement Clarity

- [x] CHK004 Is "dark theme" defined by a measurable rule rather than a theme name? [Clarity, Spec §FR-002]
- [x] CHK005 Are the dark colours given as exact values? [Clarity, Spec §FR-003, §FR-004, Clarifications]
- [x] CHK006 Is the heatmap direction (lighter means more similar) stated for the dark scale? [Clarity, Spec §US1 AS2, §FR-003]

## Requirement Consistency

- [x] CHK007 Do FR-005 and SC-003 agree that the light image is pixel-identical, including the default palette? [Consistency, Spec §FR-005, §SC-003]
- [x] CHK008 Is the table-view scope stated the same way in the edge cases and the clarifications? [Consistency, Spec §Edge Cases, Clarifications]

## Acceptance Criteria Quality

- [x] CHK009 Is the contrast threshold numeric and tied to a named standard? [Measurability, Spec §FR-004, §Assumptions]
- [x] CHK010 Can "no white background pixel" be measured on a rendered image? [Measurability, Spec §SC-001]

## Scenario and Edge Case Coverage

- [x] CHK011 Is a light but non-white custom palette addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK012 Is a theme change while the dock is open addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK013 Is the exported (off-screen) image's colour behaviour stated? [Coverage, Spec §Edge Cases]

## Non-Functional, Dependencies and Assumptions

- [x] CHK014 Is the dependency on the studio applying its theme as the application palette stated? [Assumption, Spec §Assumptions]
- [x] CHK015 Are the offline, no-spend and no-metric-change constraints stated? [Completeness, Spec §FR-006, §Assumptions]
- [x] CHK016 Is it stated that curves stay distinguishable without colour (table views remain)? [Accessibility, Spec §FR-007]
