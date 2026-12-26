# Specification Quality Checklist: A paid answer survives every way song create and provider send end

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] No implementation details (languages, frameworks, APIs) -> wrong, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): FR-001 named MG-4260's `refusedText` and the Input listed source lines; the member name is gone and the places moved to research.md; open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): No source file, function or member name is left in spec.md: `refusedText` is gone and the places are in research.md. Codes, exit codes, fields and test names are what a user or a script sees. (open again 2026-12-26 for the outside reader's second look: spec.md lines 9, 22 and 165 no longer name a local path, a branch and commit, or a signal, as the closeout read of 2026-12-26 asked) (ticked 2026-12-26: met, outside reader's second look at 00ae157e28, closeout-gate8-reader.md section "Second look": spec.md:9, 22, 165; no path, commit, signal, function or member name left)
- [x] Focused on user value and business needs -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:78 and 100: a lost answer is paid for twice.
- [x] Written for non-technical stakeholders -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): The four stories (spec.md:71-148) are readable without knowing the code.
- [x] All mandatory sections completed -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:37-279 fills every section.

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): No such marker in spec.md.
- [x] Requirements are testable and unambiguous -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): FR-001 to FR-014 each say what is shown, the exit code and the words; the combinations (file and prose, refused and repaired) are decided at spec.md:153-161 and 224-227.
- [x] Success criteria are measurable -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:261-269, all shares of runs or counts.
- [x] Success criteria are technology-agnostic (no implementation details) -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:261-269 speaks of runs, replies, attempts and exit codes.
- [x] All acceptance scenarios are defined -> wrong, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): FR-013 (a later step fails after the plan was kept) had no scenario; US1 scenario 4 added (lead); open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): US1-4 (:84-85) now covers FR-013. FR-001/002/005: US1-1; FR-009: US1-2; FR-010: US1-3; FR-006/007: US2; FR-008/003/004: US3; FR-011: US4.
- [x] Edge cases are identified -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:152-171, 12 cases.
- [x] Scope is clearly bounded -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:46, 173-179 (the stored plan that is not taken up is a separate item).
- [x] Dependencies and assumptions identified -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:271-279 names them (one is worded wrongly, see CHK020).

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria -> wrong, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): FR-013 had no scenario or criterion; scenario 4; open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): FR-013 has US1-4, FR-012 has SC-002, FR-006 SC-003, FR-004 SC-004, FR-011 SC-005; FR-014 names its own way of checking (reading).
- [x] User scenarios cover primary flows -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): Error after arrival, run file, prose, failed output (spec.md:71-148).
- [x] Feature meets measurable outcomes defined in Success Criteria -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): Gate 1's log has all five passed: core.mg4363.answer_after_exception, answer_after_write_failure, answer_after_out_failure, prose_answer_shown, answer_stdout_fails (SC-001 to SC-005).
- [x] No implementation details leak into specification -> wrong, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): as the first box; repaired; open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): As the first box; I searched the whole spec.md for file and function names. (open again 2026-12-26 for the outside reader's second look: spec.md lines 9, 22 and 165 no longer name a local path, a branch and commit, or a signal, as the closeout read of 2026-12-26 asked) (ticked 2026-12-26: met, outside reader's second look at 00ae157e28, closeout-gate8-reader.md section "Second look": spec.md:9, 22, 165)

## Notes

- The boxes stay open for the reader (lead rule 2026-12-23). The author's own reading, for the reader to check:
  - Content: the spec quotes file:line only in Input, as evidence for the fault. Command names, field names (`received`,
    `usable`), diagnostic codes, marker lines and test names are product-facing (CLAUDE.md, generic items), so they are
    not implementation details.
  - Completeness: there are no markers. Every FR has a test mode (FR-001/002/005/009/012/013 throw and sweep; FR-006/007
    out; FR-003/008 prose; FR-011 stdout; FR-004 every mode; FR-010 sweep).
  - Scope: song create and provider send only, in all three runners. Other commands' replies are excluded (Clarifications).
  - The width of FR-011 (every studio command) is settled in Clarifications; the reader may still judge it too wide for
    one MG id.
