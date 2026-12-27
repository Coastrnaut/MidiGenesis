# Specification Quality Checklist: Roles that still have to run in a session know the locks as they are

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] No implementation details (languages, frameworks, APIs) (no file, type or function is named; "copy", "record", "request" are defined in Key Entities)
- [x] Focused on user value and business needs (each story says what the person loses today)
- [x] Written for non-technical stakeholders (stories tell what the person does and sees)
- [x] All mandatory sections completed (Scenarios, Requirements, Success Criteria)

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain (six questions answered in Clarifications)
- [x] Requirements are testable and unambiguous (each names a moment and an observable result: request, record, list of changes, song)
- [x] Success criteria are measurable (counts: 5 of 5, 0 cases, 100 %, 0 locks)
- [x] Success criteria are technology-agnostic (no implementation details) (SC-001 to SC-004)
- [x] All acceptance scenarios are defined (three stories, eleven scenarios with Given, When, Then)
- [x] Edge cases are identified (missing counterpart, unreadable locks, parallel roles, other branch, edit, restart, resume, cancel)
- [x] Scope is clearly bounded (Out of Scope)
- [x] Dependencies and assumptions identified (Assumptions: MG-3947, MG-3932; a plan sets no lock)

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria (FR-001 to FR-004: story 1; FR-005: story 2; FR-006 and FR-007: story 3; FR-008: story 1 scenario 5; FR-009 and FR-010: edge cases and SC-001)
- [x] User scenarios cover primary flows (lock during a run, lock during a role's work, lock while changes wait)
- [x] Feature meets measurable outcomes defined in Success Criteria (each outcome has its story)
- [x] No implementation details leak into specification (checked by reading; ids of other features are references)
