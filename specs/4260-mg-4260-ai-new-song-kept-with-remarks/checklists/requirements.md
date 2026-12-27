# Specification Quality Checklist: An AI's new song with only remarks is kept, and a paid answer is never lost

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] No implementation details (languages, frameworks, APIs) -> wrong, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): the Assumptions named an internal function and the spec held tables of test functions; the function is now "a change of the connection settings", the tables moved to research.md; open for a second look -> second look right, reader VV (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-vv-verdicts.tsv): no function names, :: or source file names in spec.md; the test tables are in research.md
- [x] Focused on user value and business needs -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): spec.md:62, :89 (paid answers thrown away)
- [x] Written for non-technical stakeholders -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): the stories are plain; the tables of tests, the exception, are now in research.md
- [x] All mandatory sections completed -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): all sections are there (note: line 13 "reserved, enters the ledger later" is out of date)

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): no marker in the file
- [x] Requirements are testable and unambiguous -> wrong, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): the stand-in edge case ("closing doesn't ask") contradicted FR-017; now only FR-009's paid question doesn't come, FR-017 still asks; open for a second look -> second look right, reader VV (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-vv-verdicts.tsv): the stand-in edge case agrees with FR-017 and ai_answer_box.cpp:247-251 ("not used" is defined in data-model.md:20)
- [x] Success criteria are measurable -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): SC-001 to SC-012 are counts or comparisons (SC-013 added since, also a count)
- [x] Success criteria are technology-agnostic (no implementation details) -> wrong, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): SC-012 named a test program and its cases; deleted; open for a second look -> second look right, reader VV (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-vv-verdicts.tsv): SC-012 counts outcomes and names no test program
- [x] All acceptance scenarios are defined -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): US1 4, US2 6, US3 16, US4 4 scenarios
- [x] Edge cases are identified -> wrong, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): the end of the Windows session was missing; edge case added as the lead decided (edits first, MG-4370; one more try to store; the question stays only for a paid answer held by the window alone; MG-4451 later; MG-345 amendment 002); open for a second look -> second look wrong, reader VV (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-vv-verdicts.tsv): PRIVACY: the log-off case retried storing every answer, which FR-010 and SC-004 forbid for a Claude API answer with transcripts off; the retry sentence taken out (lead), the question stays; code missing: MG-4441; open for another look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): The log-off case (:195-199) no longer stores a Claude API answer again; it agrees with FR-010, SC-004 and MG-345's amendment 002, and says that the studio closes without a question until MG-4441. The clash that is left is in MG-4370 FR-002, not here.
- [x] Scope is clearly bounded -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): "For later, not built now" and the Assumptions name what is not built
- [x] Dependencies and assumptions identified -> wrong, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): "An open song can't be exchanged" held only for song folders; now names MG-4349, where the panel keeps its answer; open for a second look -> second look right, reader VV (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-vv-verdicts.tsv): the assumption agrees with MG-4349; the AI verbs panel exists only with a song folder (studio_shell.cpp:1318-1340)

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria -> wrong, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-015 had no scenario or criterion; SC-013 added; open for a second look -> second look wrong, reader VV (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-vv-verdicts.tsv): FR-019 (the store can't be opened) had no scenario, edge case or SC; edge case added; open for another look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): FR-019 has the edge case :200-201 with a result for each part (Apply not offered, answer shown, copied, saved, asked about); FR-015 has SC-013.
- [x] User scenarios cover primary flows -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): remarks only, refused, closing, edits
- [ ] Feature meets measurable outcomes defined in Success Criteria -> undecidable, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): gate 1 passed the test programs but names no single case, tasks.md:122 and :137 call two groups not built; open until the run in the joined version
- [x] No implementation details leak into specification -> wrong, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): the same places as "No implementation details", the same repair; open for a second look -> second look right, reader VV (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-vv-verdicts.tsv): SC-012 names no tests; what is left are codes the person sees

## Notes

- Boxes stay open for an independent reader (lead's rule of 2026-12-22).
