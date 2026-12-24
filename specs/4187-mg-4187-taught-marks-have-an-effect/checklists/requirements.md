# Specification Quality Checklist: Every taught chart mark has an effect or a remark

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

## Content Quality

- [ ] No implementation details (languages, frameworks, APIs)
- [x] Focused on user value and business needs -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:51-53: the writer believes the song has hand drums, softer copies or a swing that it does not have.
- [x] Written for non-technical stakeholders -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): The four stories (spec.md:55-149) use the words of the chart format, which the songwriter knows.
- [x] All mandatory sections completed -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): Every story has its reason, its independent test and scenarios; requirements, criteria and assumptions are filled (spec.md:49-280).

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): No such marker in spec.md.
- [ ] Requirements are testable and unambiguous
- [x] Success criteria are measurable -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:236-264: counts, byte comparisons, 0 differences.
- [x] Success criteria are technology-agnostic (no implementation details) -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): The criteria speak of charts, bytes, counts and version ids that a person sees; the builds named are only what is compared with.
- [ ] All acceptance scenarios are defined
- [x] Edge cases are identified -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:151-166, 9 cases.
- [x] Scope is clearly bounded -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:245-247, 268-280.
- [x] Dependencies and assumptions identified -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): MG-4253 (31), MG-4221 (202), MG-4188 (270-271), research's open choices (268-269).

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): FR-001 to FR-007 US1 to US3 and SC-001, FR-008 SC-002 and SC-006, FR-009 SC-008, FR-010 SC-003, FR-011 SC-004, FR-012 US2/7, FR-013 SC-007, FR-014 SC-008.
- [x] User scenarios cover primary flows -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): Hand drums, marks without effect, LAYER, the comparison (spec.md:55-149).
- [ ] Feature meets measurable outcomes defined in Success Criteria
- [ ] No implementation details leak into specification

## Notes

- Self-review of 2026-12-23 (boxes left open for the reader, per the lead's rule): no [NEEDS CLARIFICATION] markers; product-facing
  names (the check command, `chart.velocity.not_carried`, `--strict-warnings`) are interfaces, not implementation details. AC-2 of
  the ledger row stays open for research (Assumptions). The scope border is named in Assumptions.
- Items marked incomplete require spec updates before `/speckit-clarify` or `/speckit-plan`
