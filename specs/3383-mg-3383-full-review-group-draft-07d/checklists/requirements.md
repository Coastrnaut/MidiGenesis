# Specification Quality Checklist: Common patterns labelled apart from near-copies

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] No implementation details (languages, frameworks, APIs) -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): No source file, function or class in spec.md:1-137; `document frequency` (:102) is explained in the same bracket.
- [x] Focused on user value and business needs -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): :47-49 and :31-32: a hit says whether it is a common pattern or a near-copy, and where the pattern is held.
- [x] Written for non-technical stakeholders -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): US1 (:47-49) is plain; "6-note sequence" is explained in :27-28.
- [x] All mandatory sections completed -> wrong, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv row 122): repaired with its sentence; open until a reader has seen the repair (reader tick02, 2026-12-24: right)

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): None.
- [x] Requirements are testable and unambiguous -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): FR-002 gives numerator, denominator, the zero case, when a piece holds a sequence and an inclusive limit (US2-3: 4 of 5); FR-003 order and cap; FR-006 the rule text word for word.
- [x] Success criteria are measurable -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): :124-128: label and three sources, fault caught, equal flags for every row, unchanged bytes.
- [x] Success criteria are technology-agnostic (no implementation details) -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): Labels, flags and outputs only.
- [x] All acceptance scenarios are defined -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): common US1-1, hit unchanged US1-2, near copy US2-1, no hit US2-2, limit US2-3; no background: edge case :86 with SC-004.
- [x] Edge cases are identified -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): :86-92: no background, no shared sequence, the reference itself in it, combined mode, more than 8 pieces.
- [x] Scope is clearly bounded -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): :21-23 (no new option, not score.screen), :134-137.
- [x] Dependencies and assumptions identified -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): MG-1242, MG-1243, MG-1244, MG-3806, MG-3382; the numbers 2 and 0.8 are called not calibrated (:136).

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria -> wrong, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv row 131): repaired with its sentence; open until a reader has seen the repair (reader tick02, 2026-12-24: right)
- [x] User scenarios cover primary flows -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): Common pattern, near-copy, no hit; SC-005 the command with a declared background.
- [x] Feature meets measurable outcomes defined in Success Criteria -> undecidable, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): after gate 2; core/cli.screen_common_label not in gate 1's log (reader R167, 2026-12-24: right; SC-001..006 each on a test passed per converge.md:24-29, planted-3383-any-common-sequence.log:54,66,90 red)
- [x] No implementation details leak into specification -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): As the first box; labels and keys are report content.

## Notes

- Product-facing names (CLI commands, file names, test names, planted fault names, exit codes) are the acceptance surface,
  not implementation details. Each item is judged against spec.md with a note naming the section that meets it.
