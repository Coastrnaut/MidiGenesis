# Specification Quality Checklist: chart tools for the composer role (MG-3601)

**Purpose**: Validate the specification against the landed change (reviewed after the fact, records step)
**Created**: 2026-12-15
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

## Review against the landed code

- [x] FR-001: the composer table has the 16 listed tools; the three removed tools are gone; other roles unchanged
  (c1bad2955, `core.role_tools`, role-toolsets.md diff touches only lead_composer)
- [x] FR-002, FR-003: chart.read and lane.info return the listed fields; a non-chart song gives
  `orch.songtool.chart`; `kit_range` is "unknown" (song_tools.cpp, `composerChartTools`)
- [x] FR-004: the offered schemas have no project_id; the bridge fills it; staged chart.patch is the run's proposal
- [x] FR-005: statistics-only withholds the four chart-text tools (`ai.content_scope`)
- [x] FR-006: census, role table and pins regenerated with the registration; MCP tools/list unchanged
- [x] FR-007: no provider call in any test
- [x] FR-008..010: plain treatment, pass-scope fields and no-input format_preview, probe step (L1-L3 commits)
- [x] SC-001..003 met by the tests named in plan.md

## Notes

- Product-facing names (tool names, diagnostic codes, test names) are not implementation details (CLAUDE.md). Helper
  names in the Clarifications (`orch::plainChartText`) record a reader finding's answer and are allowed there.
- Edge cases are covered in the Clarifications: a non-chart song (FR-002 refusal), statistics-only scope, unknown kit
  range (never a pass), refused patch (a result, not a proposal), chart text from someone else's file (L1).
- Scope: Out of scope names measured benefit, kit range manifests and other roles.
