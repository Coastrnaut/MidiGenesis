# Specification Quality Checklist: Non-chord tones are classified by position and resolution, and only unexplained ones are flagged

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] No implementation details (languages, frameworks, APIs) -> wrong, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv row 85): repaired with its sentence; open until a reader has seen the repair (reader tick00, 2026-12-24: right)
- [x] Focused on user value and business needs -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): :64-68: ordinary voice leading isn't called wrong, a really wrong note is.
- [x] Written for non-technical stakeholders -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): US1 (:64-66) tells the held C over G in words; each class is defined in :124-138 with "step" and "strong" explained.
- [x] All mandatory sections completed -> wrong, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv row 89): repaired with its sentence; open until a reader has seen the repair (reader tick00, 2026-12-24: right)

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): None in spec.md:1-170.
- [x] Requirements are testable and unambiguous -> wrong, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): a part under a chord written again had two classes (FR-002 against the edge case); repaired as CHK004; open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): FR-002 (:123-138) gives the order, the words "step" and "strong", the chord of the resolution and one rule for a chord written again, the same as :40-42 and :108-109. The case "next note starts before the suspended part" stands in :43 and :110.
- [x] Success criteria are measurable -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): :157-161: 1 suspension and 0 flagged, 1 flagged, 4 passing and 0 flagged, 0 non-chord tones; I counted the 4 by hand over C, F, G, C (D, G, A, D).
- [x] Success criteria are technology-agnostic (no implementation details) -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): Counts of notes and unchanged outputs only.
- [x] All acceptance scenarios are defined -> wrong, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): appoggiatura and neighbour had no scenario of their own; US1 scenarios 4 and 5 added; open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): Suspension US1-1, unexplained US1-2, appoggiatura US1-4, neighbour US1-5, passing US2-1; fixtures of 4 and 5 give those classes by FR-002. "accented" is only denied (US1-5), never shown: a note, no gap in the rule.
- [x] Edge cases are identified -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): :104-115, nine cases, with overlap, chord written again, first and last note, unresolved hold.
- [x] Scope is clearly bounded -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): FR-007 (:146-147) and :166-170 (other figures, other voices, window).
- [x] Dependencies and assumptions identified -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): :165 (MG-3375), FR-005 (MG-2039), :169 (MG-1054).

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria -> wrong, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv row 98): repaired with its sentence; open until a reader has seen the repair (reader tick00, 2026-12-24: right)
- [x] User scenarios cover primary flows -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): A held melody note, a wrong note, a returning note, a leap and step, a walking bass.
- [x] Feature meets measurable outcomes defined in Success Criteria -> undecidable, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): after gate 2; evaluation.non_chord_class not in gate 1's log (reader tick00, 2026-12-24: right)
- [x] No implementation details leak into specification -> wrong, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv row 86): repaired with its sentence; open until a reader has seen the repair (reader tick00, 2026-12-24: right)

## Notes

- Product-facing names (CLI commands, file names, test names, planted fault names, exit codes) are the acceptance surface,
  not implementation details. Each item is judged against spec.md with a note naming the section that meets it.
