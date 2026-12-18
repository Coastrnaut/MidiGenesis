# Specification Quality Checklist: metrics say "unknown" when their input is missing (MG-3527)

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] No implementation details (languages, frameworks, APIs). The impact section names the affected surfaces and one source file so the lead can review the score risk; the requirements themselves describe behaviour.
- [x] Focused on user value and business needs
- [x] Written for non-technical stakeholders as far as a metrics change allows
- [x] All mandatory sections completed

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain
- [x] Requirements are testable and unambiguous. FR-004's value is left to the plan by design, but the requirement (one rule, versioned, named in the record) is testable.
- [x] Success criteria are measurable
- [x] Success criteria are technology-agnostic (no implementation details)
- [x] All acceptance scenarios are defined
- [x] Edge cases are identified
- [x] Scope is clearly bounded (the confidence rename is excluded; four metrics, caps, composites, descriptors)
- [x] Dependencies and assumptions identified

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria
- [x] User scenarios cover primary flows
- [x] Feature meets measurable outcomes defined in Success Criteria
- [x] No implementation details leak into specification

## Notes

- Specify only, per the lead: planning waits for the lead's review of "What this would change".
