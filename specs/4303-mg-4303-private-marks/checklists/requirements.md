# Specification Quality Checklist: Real private marks (MG-4303)

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] No implementation details (languages, frameworks, APIs) -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): I searched spec.md for source files, functions and fields: none. Paths are public pages; the three test names in a clarification (:36), the two MCP servers and fingerprints (explained by their effect in :44) aren't inner parts of the code.
- [x] Focused on user value and business needs -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): The stories start from a person's need: a vocal line that nobody may see yet (:76-78), knowing before each send (:99), a mark that never disappears silently (:128).
- [x] Written for non-technical stakeholders -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): \"Words used here\" (:19-29) explains mark, route, AI, cleaned copy, leave out and refuse; the canary is explained at :82; the owner's questions (:61-70) are in plain words.
- [x] All mandatory sections completed -> wrong, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv row 365): repaired with its sentence (lead decisions 3 and 6 for rows 355, 360, 367, 373); open until a reader has seen the repair (reader tick00, 2026-12-24: right)

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): 0 markers in spec.md. The owner's open questions O2 and O4 to O8 (:64-70) each have a recommended answer that counts until the owner decides (:48).
- [x] Requirements are testable and unambiguous -> wrong, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-003 against the clarification, and the AI definition left out an approved server on another computer of the network (providersettings.cpp:376-381); both repaired (lead 2026-12-23); open for a second look -> spec.md:34 now gives both cases of New song with AI (lead 2026-12-23); the new-song case beside a marked song has no test yet (tests/gui/test_private_routes.cpp has r3_create only for the inside case): open, given to a263 by the lead -> wrong, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv row 367): repaired with its sentence (lead decisions 3 and 6 for rows 355, 360, 367, 373); open until a reader has seen the repair (reader tick00, 2026-12-24: right)
- [x] Success criteria are measurable -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): Each of SC-001 to SC-009 has a count, a share or a time (0 canaries on 12 routes, 13 steps: US3-1 lists exactly 13, 20 kinds of damage, 3 steps, 50 ms).
- [x] Success criteria are technology-agnostic (no implementation details) -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): :434-447 speak of routes, songs, files, marks and steps of a person; MCP is a public way in, not a choice of technology made here.
- [x] All acceptance scenarios are defined -> wrong, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv row 370): repaired with its sentence (lead decisions 3 and 6 for rows 355, 360, 367, 373); open until a reader has seen the repair (reader tick00, 2026-12-24: right)
- [x] Edge cases are identified -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): :209-234 has 24 cases: notes over the edge of a range, copies, moved bars, rebuilds, two branches, empty rest, same names, two programs, undo, change of song, closed song, late answers, overlapping marks.
- [x] Scope is clearly bounded -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): The table of stages (:271-277), \"Not routes\" (:265-267) and the Assumptions (:453-462: single notes, other programs, files given away) draw the border. (The stage of AC-21 is counted in CHK035.)
- [x] Dependencies and assumptions identified -> wrong, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): stage 2's needs differed at spec.md:435 and :439; repaired as CHK030; open for a second look -> wrong, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv row 373): repaired with its sentence (lead decisions 3 and 6 for rows 355, 360, 367, 373); open until a reader has seen the repair (reader tick00, 2026-12-24: right)

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria -> wrong, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-029 had no scenario or criterion and could not be seen in stage 1; FR-029 split by stage (lead); open for a second look -> wrong, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv row 374): repaired with its sentence (lead decisions 3 and 6 for rows 355, 360, 367, 373); open until a reader has seen the repair (reader tick00, 2026-12-24: right)
- [x] User scenarios cover primary flows -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): Mark and unmark (US1), send and refusal (US2), life of the song (US3), assistants and roles (US4), saved work (US5), older songs (US6).
- [x] Feature meets measurable outcomes defined in Success Criteria -> undecidable, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): after gate 2; no private.* test in gate 1's log (reader tick00, 2026-12-24: right)
- [x] No implementation details leak into specification -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): As the first box; storage is described by what it must do (FR-010, FR-019), not by a format.

## Notes

- Every box is open on purpose (lead's ruling of 2026-12-22): a reader who didn't write the specification judges them.
