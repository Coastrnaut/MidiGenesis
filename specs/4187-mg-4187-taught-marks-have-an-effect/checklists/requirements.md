# Specification Quality Checklist: Every taught chart mark has an effect or a remark

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] No implementation details (languages, frameworks, APIs) -> wrong, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): the check-corpus clarification named scripts/experiments/studio.py; now "No script in the repository reads the field"; open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): No source file or function name is left; the script's name is replaced by \"No script in the repository reads the field\" (:45-46). Commands, codes, fields and version ids are public.
- [x] Focused on user value and business needs -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:51-53: the writer believes the song has hand drums, softer copies or a swing that it does not have.
- [x] Written for non-technical stakeholders -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): The four stories (spec.md:55-149) use the words of the chart format, which the songwriter knows.
- [x] All mandatory sections completed -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): Every story has its reason, its independent test and scenarios; requirements, criteria and assumptions are filled (spec.md:49-280).

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): No such marker in spec.md.
- [x] Requirements are testable and unambiguous -> wrong, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): (1) FR-014 kept bytes for any one chart version, but CHART 2/3 tables change (chart_check.cpp:577): FR-014 now says only CHART 1 keeps its bytes, CHART 2/3 change, stored tables are not rewritten and raw_notes/source_notes are never compared across rules versions (lead and research ruling 2026-12-23); (2) FR-013 now names /19 to /21 (MG-4221); (3) FR-010 now points to SC-003's list and names the marks left out with the reason. SC-003 lists ten left-out marks, not eleven; open for a second look -> wrong, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv row 334): repaired with its sentence; open until a reader has seen the repair (reader tick00, 2026-12-24: right)
- [x] Success criteria are measurable -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:236-264: counts, byte comparisons, 0 differences.
- [x] Success criteria are technology-agnostic (no implementation details) -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): The criteria speak of charts, bytes, counts and version ids that a person sees; the builds named are only what is compared with.
- [x] All acceptance scenarios are defined -> wrong, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): FR-013 and FR-014 had no scenario; US2 scenarios 8 and 9 added; open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): US2-8 (:108) covers FR-013's refusal of an unknown version and US2-9 (:109-110) FR-014's `mixed`; the other mixes are in SC-008, the held joined reply in SC-007.
- [x] Edge cases are identified -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:151-166, 9 cases.
- [x] Scope is clearly bounded -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:245-247, 268-280.
- [x] Dependencies and assumptions identified -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): MG-4253 (31), MG-4221 (202), MG-4188 (270-271), research's open choices (268-269).

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): FR-001 to FR-007 US1 to US3 and SC-001, FR-008 SC-002 and SC-006, FR-009 SC-008, FR-010 SC-003, FR-011 SC-004, FR-012 US2/7, FR-013 SC-007, FR-014 SC-008.
- [x] User scenarios cover primary flows -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): Hand drums, marks without effect, LAYER, the comparison (spec.md:55-149).
- [x] Feature meets measurable outcomes defined in Success Criteria -> undecidable, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): after gate 2; no core.chart_marks_*, core.chart_rules_versions_*, cli.chart_marks* or cli.chart_check_corpus_rules test in gate 1's log (reader tick00, 2026-12-24: right)
- [x] No implementation details leak into specification -> wrong, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): as the first box; repaired; open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): As the first box.

## Notes

- Self-review of 2026-12-23 (boxes left open for the reader, per the lead's rule): no [NEEDS CLARIFICATION] markers; product-facing
  names (the check command, `chart.velocity.not_carried`, `--strict-warnings`) are interfaces, not implementation details. AC-2 of
  the ledger row stays open for research (Assumptions). The scope border is named in Assumptions.
- Items marked incomplete require spec updates before `/speckit-clarify` or `/speckit-plan`
