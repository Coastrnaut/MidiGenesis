# Specification Quality Checklist: Local match summary under the global threshold

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] No implementation details (languages, frameworks, APIs) -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): No source file, function or class in spec.md:1-164; file names are the public page and one stored test file (:138-139).
- [x] Focused on user value and business needs -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): :35-38: today eight short passages and one long one both read "64 notes in common".
- [x] Written for non-technical stakeholders -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): :57-59 in plain words; "overlap" and "passage" are explained in :29-34.
- [x] All mandatory sections completed -> wrong, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv row 107): repaired with its sentence; open until a reader has seen the repair (reader tick01, 2026-12-24: right)

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): None.
- [x] Requirements are testable and unambiguous -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): FR-002 gives the four states as a rule, FR-003 each number with its counting point (before the cap, in the reference's beats), FR-004 the exact line for each state and for changed notes.
- [x] Success criteria are measurable -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): SC-002 (8, 8, 64) and (64, 1, 64); SC-003 1 place, 8 notes, 8 beats; SC-004 bytes.
- [x] Success criteria are technology-agnostic (no implementation details) -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): Numbers of the report, states and unchanged bytes only.
- [x] All acceptance scenarios are defined -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): Each of the four states has a scenario (US1 2, 4, 5, 6), the run and places US1-1, the total US2-1. The line for a passage with a changed note stands only in SC-006 (:155), which gives input and result.
- [x] Edge cases are identified -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): :103-109: every state, a tie, more than 64 passages, other modes; reference without rows :22-23.
- [x] Scope is clearly bounded -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): FR-005, FR-006 (:134-138), :164 (album guard).
- [x] Dependencies and assumptions identified -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): MG-669, MG-3806, MG-1243/1244, MG-3348 (:29-40), MG-746 (:164).

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria -> wrong, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv row 116): repaired with its sentence; open until a reader has seen the repair (reader tick01, 2026-12-24: right)
- [x] User scenarios cover primary flows -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): One short match, faster copy, whole copy, no match, many short against one long; SC-006 the command on files.
- [x] Feature meets measurable outcomes defined in Success Criteria -> undecidable, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): after gate 2; core/cli.screen_local_summary not in gate 1's log (reader tick01, 2026-12-24: right)
- [x] No implementation details leak into specification -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): As the first box; `local_summary` and its keys are what the person reads in the report.

## Notes

- Product-facing names (CLI commands, file names, test names, planted fault names, exit codes) are the acceptance surface,
  not implementation details. Each item is judged against spec.md with a note naming the section that meets it.
