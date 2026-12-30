# Specification Quality Checklist: "Save & close" in Run controls really closes (MG-4405)

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] No implementation details (languages, frameworks, APIs) -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): no class or function
- [x] Focused on user value and business needs -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): spec.md:34-37, :53-56
- [x] Written for non-technical stakeholders -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): told by what the person presses and sees
- [x] All mandatory sections completed -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): all sections are there

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): no marker
- [x] Requirements are testable and unambiguous (independent reader, C:/GIT/MidiGenesis-tmp/closeout/reads-g31.md, sha256 236ff62cc7, read at 786db0593f: both faults are mended) Earlier: wrong, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): US2-1 "no record of a normal close" is false for a song closed normally before; now "no new record", as SC-002; open for a second look -> wrong, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv row 13): repaired with its sentence
- [x] Success criteria are measurable -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): counts
- [x] Success criteria are technology-agnostic (no implementation details) -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): no tool named
- [x] All acceptance scenarios are defined -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): US1 3, US2 2 scenarios
- [x] Edge cases are identified -> wrong, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): a paid request under way was missing: after "Stop the request and close" the window closes later by itself (MG-4399 US2-7), so "the studio stayed open" is untrue; edge case added; code missing: session_controls_bar.cpp:226-231 says "stayed open" whenever close() returns false; open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): spec.md:79-80 holds the missing case; the text agrees with the status bar ("The studio closes when the AI request has stopped.", mainwindow.cpp:3568 in the gate 2 copy). Code still missing in both copies: SessionControlsBar::closeRefused always says "stayed open".
- [x] Scope is clearly bounded -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): Assumptions: Pause and the closing questions belong to others
- [x] Dependencies and assumptions identified -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): MG-4260, 3939, 4399, 370 named

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria -> wrong, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-008 (the guide) had none; SC-005; open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): FR-008 has SC-005 (spec.md:107), true at docs/guides/ai-composer.md:504; FR-001: SC-001; FR-002: SC-002; FR-003: US1-1; FR-004: SC-003; FR-005: US2-1; FR-006: edge :75. FR-007 is a plain "sends nothing".
- [x] User scenarios cover primary flows -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): it closes; it stays open
- [x] Feature meets measurable outcomes defined in Success Criteria -> undecidable for reader RR (no named plant log); now right: gate 1 (C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log) passed test_save_and_close_closes and backlog.mg4405.ac01..ac03, and all six plants of quickstart.md are caught on f7e9e85029 (C:/GIT/MidiGenesis-tmp/spec6-logs/kept-answers/plants-table.txt and plants-table-2.txt: false-close, text-hidden, not-connected, reason-hidden, always-paused, silent-stay); SC-005 is the guide, CHK013
- [x] No implementation details leak into specification -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): as "No implementation details"

## Notes

- Every box stays open: an independent reader judges them.
