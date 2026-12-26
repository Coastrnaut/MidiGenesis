# Specification Quality Checklist: Album export never deletes the workspace or a folder it did not create

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

## Content Quality

- [ ] No implementation details (languages, frameworks, APIs)
- [ ] Focused on user value and business needs
- [ ] Written for non-technical stakeholders
- [ ] All mandatory sections completed

## Requirement Completeness

- [ ] No [NEEDS CLARIFICATION] markers remain
- [ ] Requirements are testable and unambiguous
- [ ] Success criteria are measurable
- [ ] Success criteria are technology-agnostic (no implementation details)
- [ ] All acceptance scenarios are defined
- [ ] Edge cases are identified
- [ ] Scope is clearly bounded
- [ ] Dependencies and assumptions identified

## Feature Readiness

- [ ] All functional requirements have clear acceptance criteria
- [ ] User scenarios cover primary flows
- [ ] Feature meets measurable outcomes defined in Success Criteria
- [ ] No implementation details leak into specification

## Notes

- Outside spec review 2026-12-25: every item judged against spec.md, plan.md and contracts/ and ticked. Product-facing
  names (`midigenesis_ws album export`, `ws.cli.inside_workspace`, `ws.cli.exists`, `workspace.album_cli`,
  `listen.cli_packet`) are contract names, not implementation details; the Background section cites code (file:line) as
  evidence only. No [NEEDS CLARIFICATION] markers. Scope fixed by the audit table and OD-4721-1 (out of scope, follow-up
  note).
- J4721 outside judge (MidiGenesis-tmp/research-r/J4721/report.md), 2026-12-25: "Requirements are testable and
  unambiguous" (M4, H3), "Success criteria are measurable" and "Feature meets measurable outcomes" (SC-005, B2) are open
  again for research's re-check after the revision of 2026-12-25; every other tick is kept.
- J4721b re-check (MidiGenesis-tmp/research-r/J4721/report-b.md, section "Checklist items (requirements.md)"), 2026-12-25:
  "Requirements are testable and unambiguous" ticked (M4, H3 closed); "Success criteria are measurable" ticked (SC-005);
  "Feature meets measurable outcomes" ticked (SC-005 reachable; ALB-057 runs on Linux and macOS only, T029 open). "Edge
  cases are identified" is open again for N1 (a second path to a folder inside DIR); the clarify session of the re-check
  adds the edge case and FR-002's upward walk from T, and research judges the item from the built result.
- J4721c re-check (MidiGenesis-tmp/research-r/J4721/report-c.md), 2026-12-25: research judged "Edge cases are identified"
  met (N1 closed: edge case for a second path inside DIR, FR-002 upward walk); ticked. The lead's decision after Music's
  review adds the FR-013/FR-014 edge cases (overwrite of a folder that is not an unchanged earlier export; a target that
  appears without `--overwrite`).
