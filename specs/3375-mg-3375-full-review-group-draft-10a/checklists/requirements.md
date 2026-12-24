# Specification Quality Checklist: Chord fit per note segment, by count and by duration

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

## Content Quality

- [ ] No implementation details (languages, frameworks, APIs) -> wrong, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-003 used the C++ member names chordToneTicks, coveredTicks, uncoveredTicks; now in words with the output name uncovered_ticks; open for a second look
- [ ] Focused on user value and business needs
- [ ] Written for non-technical stakeholders
- [ ] All mandatory sections completed

## Requirement Completeness

- [ ] No [NEEDS CLARIFICATION] markers remain
- [ ] Requirements are testable and unambiguous
- [ ] Success criteria are measurable
- [ ] Success criteria are technology-agnostic (no implementation details)
- [ ] All acceptance scenarios are defined -> wrong, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-005 (the assistant's way, refusal without a plan) had no scenario; US1 scenario 4 added; open for a second look
- [ ] Edge cases are identified
- [ ] Scope is clearly bounded
- [ ] Dependencies and assumptions identified

## Feature Readiness

- [ ] All functional requirements have clear acceptance criteria
- [ ] User scenarios cover primary flows
- [ ] Feature meets measurable outcomes defined in Success Criteria -> undecidable, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): after gate 2; evaluation.chord_fit_segments not in gate 1's log
- [ ] No implementation details leak into specification -> wrong, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): as the first box (FR-003); repaired; open for a second look

## Notes

- Product-facing names (CLI commands, file names, test names, planted fault names, exit codes) are the acceptance surface,
  not implementation details. Each item is judged against spec.md with a note naming the section that meets it.
