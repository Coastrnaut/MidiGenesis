# Specification Quality Checklist: The critique check compares a sentence with the right finding (MG-4291)

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] No implementation details (languages, frameworks, APIs) -> reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right
- [x] Focused on user value and business needs (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] Written for non-technical stakeholders (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] All mandatory sections completed (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] Requirements are testable and unambiguous (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: wrong: FR-017 long dash; corrected with II's text (da78ec99a3); open for a second look) -> reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right on second look at cf0460ec29 (da78ec99a3) -> reopened: wrong (small) on reader GG round 2 at 96d06b42c9, C:/GIT/MidiGenesis-tmp/rechecks/read-gg-repairs-2.md; the lead took GG's sentence, checked at the named place; open for a second look (spec.md:129 only decimals and percent signs stop a range, critique_check.cpp:171; FR-017 "and" only after "bars", :180) -> right, reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv): FR-017 gives each spelling and the "and" rule as barRanges does (critique_check.cpp:170-189); FR-004, FR-015, FR-016 split the labels without overlap, each with a case
- [x] Success criteria are measurable (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] Success criteria are technology-agnostic (no implementation details) -> reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right
- [x] All acceptance scenarios are defined (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] Edge cases are identified (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: wrong: edge case spec:130; corrected with II's text (da78ec99a3); open for a second look) -> reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right on second look at cf0460ec29 (da78ec99a3) -> reopened: wrong (small) on reader GG round 2 at 96d06b42c9, C:/GIT/MidiGenesis-tmp/rechecks/read-gg-repairs-2.md; the lead took GG's sentence, checked at the named place; open for a second look (as R06: the edge case of spec.md:129) -> right, reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv): the dash edge case (decimals and percent stop a range, a whole number read as its end as a known limit, a spaced em dash separates) is the regex at critique_check.cpp:171 and plainDashes; the other limits listed
- [x] Scope is clearly bounded (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] Dependencies and assumptions identified (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] User scenarios cover primary flows (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] Feature meets measurable outcomes defined in Success Criteria (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: each SC has a test, passed in w1-t1.log:2081-2085, 1637, 2960; the gate must show them again) -> right, reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv): gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log, SC-001, 002, 004 by core.critique_right_finding #3358 and core.studio_critique_right_finding #3360, SC-003 by core.r6_critique_match #456 and core.critique_rates #3128, all passed
- [x] No implementation details leak into specification (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)

## Notes

- The boxes are open on purpose: a reader who did not write the specification judges them.
