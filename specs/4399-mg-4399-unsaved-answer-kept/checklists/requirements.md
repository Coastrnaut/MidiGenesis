# Specification Quality Checklist: An unsaved AI answer is tried again and never lost without a question (MG-4399)

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] No implementation details (languages, frameworks, APIs) -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): no class or function; "the function that shows their question" is prose
- [x] Focused on user value and business needs -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): spec.md:43-47, :65-68
- [x] Written for non-technical stakeholders -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): told by what the person sees
- [x] All mandatory sections completed -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): all sections are there

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): no marker
- [x] (opened again 2026-12-31, closeout/reads-low-18.md section 8; amendments/001.md has since moved the part that depends on MG-4441; for a reader to judge with it) Requirements are testable and unambiguous -> wrong, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): US3-1 had no condition while FR-006 let a session without a folder be replaced, and SC-002 said "1 question" against two in US2-7; lead's decision: never replaced without a question (US3-2, FR-006, edge cases; MG-4441); SC-002 "1 question about the unsaved answer"; open for a second look -> second look wrong, reader VV (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-vv-verdicts.tsv): the clarification, contract :11 and row 10 and plan.md:20 knew only the refusal, and FR-006 did not say what follows a successful try; clarification, FR-006, contract row 10/10b and plan step 6 repaired (contract :11 is the refusal text, which still holds in a song folder); open for another look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): FR-006 (:162-166) says what follows a successful try, a failed one, and the case without a folder. Clarification :29-31, US3-1/2, edge cases :117-121, contract rows 10 and 10b and plan step 6 (:20-21) say the same.
- [x] Success criteria are measurable -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): counts, SC-001 to SC-004 (SC-005 added since)
- [x] Success criteria are technology-agnostic (no implementation details) -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): no tool named
- [x] All acceptance scenarios are defined -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): US1 3, US2 7, US3 1 scenarios (US3-2 added since)
- [x] (opened again 2026-12-31, closeout/reads-low-18.md section 8: ticked against its own note, "open until MG-4441 is built and tested"; amendments/001.md has since moved the log-off case to MG-4441 and MG-4451; for a reader to judge with it) Edge cases are identified -> wrong, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): the end of the Windows session was missing; edge case added as the lead decided; MG-4441 builds it, open until it is in and tested; open for a second look -> second look right, reader VV (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-vv-verdicts.tsv); stays open by the lead's rule until MG-4441 builds the log-off case and it is tested -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): As a text right, as in my second look: :138-141 agrees with MG-345's amendment 002 (a composer session's answer is stored by its own route). The box stays open by the lead's rule until MG-4441 is built and tested.
- [x] Scope is clearly bounded -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-009 and Assumptions
- [x] Dependencies and assumptions identified -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): MG-4260, 4349, 4103, 330, 1590 named (MG-3939 was CHK021)

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria -> wrong, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-010 had none; SC-005; open for a second look -> second look right, reader VV (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-vv-verdicts.tsv): FR-010 was the open one; SC-005 measures it
- [x] User scenarios cover primary flows -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): retry, close, new session
- [ ] Feature meets measurable outcomes defined in Success Criteria -> undecidable, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): gate 1 passed test_unsaved_answer_kept and backlog.mg4399.ac01..ac12; SC-004 wants planted-fault runs, no line in work/plants/results.tsv; FR-006 without a folder waits for MG-4441 -> plant tables (C:/GIT/MidiGenesis-tmp/spec6-logs/kept-answers/plants-table.txt, -2.txt): 13 of the 15 plants of quickstart.md caught, no-retry-button names no test (as quickstart.md says), any-folder is in no table; open for that run and for MG-4441
- [x] No implementation details leak into specification -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): as "No implementation details"

## Notes

- Every box stays open: an independent reader judges them.
