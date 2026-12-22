# Accessibility Requirements Checklist: MG-2787 Extends MG-541 Accessibility gate

**Purpose**: Unit tests for the requirements of the four gate additions
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirement-quality item met, not that code is done.

## Requirement Completeness

- [x] CHK001 - Is the colour a canvas text is measured against defined (anchor point, paint order, compositing)? [Completeness, Spec §FR-001, Clarifications Q2]
- [x] CHK002 - Is the threshold (4.5:1) and the set of themes stated for canvas text? [Completeness, Spec §FR-001]
- [x] CHK003 - Is the set of panels covered by the reading-order rule enumerable (every dock of the Studio 2.0 shell)? [Completeness, Spec §FR-002, Clarifications Q3]
- [x] CHK004 - Is each bridge rule listed with its condition? [Completeness, Spec §FR-003]
- [x] CHK005 - Are the three recovery properties (text, focus, next Tab target) all stated? [Completeness, Spec §FR-005]

## Requirement Clarity

- [x] CHK006 - Is "upward move" quantified (over 24 px) and the allowed count (one, the wrap) stated? [Clarity, Spec §FR-002]
- [x] CHK007 - Is the AC-4 prompt and refusal identified (Compose description, on-page refusal)? [Clarity, Clarifications Q1]
- [x] CHK008 - Are the refusal cases in US4 ones that keep text in the field (not the empty case)? [Clarity, Spec §US4]

## Requirement Consistency

- [x] CHK009 - Do the bridge-rule exemptions (scroll-viewport clipping, hidden pages) agree between Edge Cases and research R3? [Consistency]
- [x] CHK010 - Do the test names in the spec, plan and contract agree (backlog.r8_514.ac01..ac04 and _planted)? [Consistency]

## Acceptance Criteria Quality

- [x] CHK011 - Does each success criterion have a count (0 findings, 5 of 5 rule cases, 2 of 2 refusal texts, 4 of 4 planted)? [Measurability, Spec §SC-001..005]
- [x] CHK012 - Is each planted passed state described precisely enough to build? [Measurability, Spec §FR-006]

## Edge Case Coverage

- [x] CHK013 - Are translucent layers, text over no rectangle and panels with fewer than two controls covered? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK014 - Is the offline/no-download rule stated? [Constraint, Spec §FR-007]
- [x] CHK015 - Does the spec avoid claiming a real Axe.Windows, Narrator or human result? [Honesty, Spec §Assumptions, Clarifications Q4]
- [x] CHK016 - Is independence from offscreen font widths addressed (position tolerance; contrast from data, not pixels)? [Reliability, plan Constraints, research R1]

## Dependencies & Assumptions

- [x] CHK017 - Is the follow-up for other painted widgets not measured here recorded as an assumption? [Assumption, Spec §Assumptions]

## Notes

- Reviewed right after generation; US4 wording (CHK008) and the clipping exemption (CHK009) fixed in the spec first.
