# Specification Quality Checklist: Chord fit per note segment, by count and by duration

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] No implementation details (languages, frameworks, APIs) -> wrong, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-003 used the C++ member names chordToneTicks, coveredTicks, uncoveredTicks; now in words with the output name uncovered_ticks; open for a second look -> wrong, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv row 69): repaired with its sentence; open until a reader has seen the repair (reader tick02, 2026-12-24: right)
- [x] Focused on user value and business needs -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): :62-65: the person sees that half of a held note clashes; :16-17: both views of a long suspension.
- [x] Written for non-technical stakeholders -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): US1 (:62-65) tells the held E over C and G in words; field names appear only as what the person reads in the output.
- [x] All mandatory sections completed -> wrong, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv row 73): repaired with its sentence; open until a reader has seen the repair (reader tick02, 2026-12-24: right)

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): None in spec.md:1-149.
- [x] Requirements are testable and unambiguous -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): FR-001 gives cut points, order and fields; FR-002 numerator, denominator and null; FR-005 the refusal with its code; joined and rewritten chords are settled in :25-36.
- [x] Success criteria are measurable -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): :138-142: 2 segments, 0.5 and 8/9, byte identity, sums.
- [x] Success criteria are technology-agnostic (no implementation details) -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): Shares, segments and outputs only; the fixture folder in SC-003 is a test name.
- [x] All acceptance scenarios are defined -> wrong, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-005 (the assistant's way, refusal without a plan) had no scenario; US1 scenario 4 added; open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): US1-4 (:81-82) covers the assistant's way without a plan; US1 1-3 and US2 1-2 the rest.
- [x] Edge cases are identified -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): :98-107: zero length, chord written again, nothing covered, overlapping chords, no chord map, many notes, percussion.
- [x] Scope is clearly bounded -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): FR-004, FR-006 (:124-128) and :149 (the window goes elsewhere).
- [x] Dependencies and assumptions identified -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): MG-2039 as the base (:12-14, :146-147), decision 325 (:128).

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): FR-001: SC-001; FR-002: SC-002; FR-003: SC-004; FR-004: US1-3 and SC-003; FR-005: US1-4; FR-006 is its own check (no row).
- [x] User scenarios cover primary flows -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): Segments on the command line, the refusal over MCP, both shares side by side.
- [x] Feature meets measurable outcomes defined in Success Criteria -> undecidable, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): after gate 2; evaluation.chord_fit_segments not in gate 1's log (reader tick02, 2026-12-24: right)
- [x] No implementation details leak into specification -> wrong, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): as the first box (FR-003); repaired; open for a second look -> wrong, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv row 70): repaired with its sentence; open until a reader has seen the repair (reader tick02, 2026-12-24: right)

## Notes

- Product-facing names (CLI commands, file names, test names, planted fault names, exit codes) are the acceptance surface,
  not implementation details. Each item is judged against spec.md with a note naming the section that meets it.
