# Specification Quality Checklist: MG-2531 Excluded-bar listing for the payload preview

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] No implementation details (languages, frameworks, APIs)
- [x] Focused on user value and business needs
- [x] Written for non-technical stakeholders
- [x] All mandatory sections completed

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain
- [x] Requirements are testable and unambiguous
- [x] Success criteria are measurable
- [x] Success criteria are technology-agnostic (no implementation details)
- [x] All acceptance scenarios are defined
- [x] Edge cases are identified
- [x] Scope is clearly bounded
- [x] Dependencies and assumptions identified

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria
- [x] User scenarios cover primary flows
- [x] Feature meets measurable outcomes defined in Success Criteria
- [x] No implementation details leak into specification

## Notes

- The CTest name `backlog.mg2531.ac01` is a product-facing test name (project rule), not an implementation detail.
- AC-2..AC-7 are covered by earlier reviews; the dialog display is a proposed split (another slot).

## Review notes (2026-12-22, per item, after the FR-004 fix in this commit)

- No implementation details: rows are described by reason names the preview shows; no code names.
- Focused on user value: US1 "Why this priority" (be sure a passage stays private).
- Non-technical stakeholders: scenarios use bars and tracks.
- Mandatory sections: all present.
- No [NEEDS CLARIFICATION]: none; four answers in Clarifications.
- Testable and unambiguous: FR-001..005 give rows, order, text and refusal conditions; FR-004 example now uses the real reference form.
- SC measurable: SC-001 100% / 0, SC-002 2 of 2, SC-003 byte-equal digest, SC-004 0 connections.
- SC technology-agnostic: outcomes only.
- Acceptance scenarios: US1 AC1-3, US2 AC1-2.
- Edge cases: start/end selection, past the end, unselected track, open-ended, overlapping/every-track regions, private tracks, no content.
- Scope bounded: Assumptions (AC-2..AC-7 covered elsewhere; dialog display is a split).
- Dependencies: Dependency line (MG-487, MG-488, MG-2480).
- FRs have acceptance criteria: FR-001 -> US1/AC1; FR-002 -> US1/AC2; FR-003 -> fixed order (deterministic check); FR-004 -> US1/AC1, AC3; FR-005 -> US2/AC1-2; FR-006 -> SC-003.
- Primary flows: US1 (listing) and US2 (cross-check).
- Measurable outcomes met: each SC maps to a check in backlog.mg2531.ac01 (FR-007).
- No implementation leak: CTest name is product-facing (Notes).
