# Specification Quality Checklist: Open paid Claude API calls are shown when the studio reopens

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-25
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

- Outside review 2026-12-25 (reviewer who did not write the spec): every item judged against spec, plan, contracts and the
  code at origin/main and ticked. Implementation details: the file:line citations sit in Background as facts; FR text names only
  product-facing files, folders, refusal codes and the `gen.arms_mixed` code (CLAUDE.md: product-facing names are not
  implementation details). Requirements were made testable where the money checklist found gaps (FR-001, FR-002, FR-007,
  FR-008, SC-001, SC-004, edge cases).
- Validation pass at specify (2026-12-25): no [NEEDS CLARIFICATION] markers. File:line citations in Background are facts
  for the plan; folder and file names are product-facing (MG-3655 FR-012), not implementation design.
- 2026-12-25 revision: four items put back open for research's re-check after the outside judge J4716
  (C:/GIT/MidiGenesis-tmp/research-r/J4716/report.md): testable (FR-001 doors and key, FR-004 late answer), edge cases
  (settled-but-open, resent, no-question window), FR acceptance (FR-008 cross-project sum) and primary flows (`.mgproj` and New
  Song doors). The spec now addresses each; research ticks them after its re-check.
- 2026-12-25 second revision (research's re-check J4716b, C:/GIT/MidiGenesis-tmp/research-r/J4716/report-b.md): FR
  acceptance and primary flows ticked as research judged (14 of 16); "testable" and "edge cases" stay open for research's
  judgement of N1 and H5 on the built result.

- 2026-12-25 (J4716c, C:/GIT/MidiGenesis-tmp/research-r/J4716/report-c.md section 4): "testable and unambiguous" ticked (N1 fixed, spec FR-002; H4 fixed) and "edge cases" ticked (spec edge cases: uncertain settle, resent amount). 16/16.
