# Specification Quality Checklist: A song that did not close normally is asked about from every door

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] No implementation details (languages, frameworks, APIs) -> wrong on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md); the text is repaired by its builder (a7d59 on fix/small-waiting or a612), then a second look -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): no class or function left; codes and --workspace are public names
- [x] Focused on user value and business needs -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] Written for non-technical stakeholders -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] All mandatory sections completed -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] Requirements are testable and unambiguous -> wrong on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md); the text is repaired by its builder (a7d59 on fix/small-waiting or a612), then a second look -> wrong, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-005 and the clarification gave different conditions; FR-005 repaired as CHK006; open for a second look -> second look right, reader VV (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-vv-verdicts.tsv): FR-005 says which record counts and what a tie gives; document.cpp:1404-1442 does it
- [x] Success criteria are measurable -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] Success criteria are technology-agnostic (no implementation details) -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] All acceptance scenarios are defined -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] Edge cases are identified -> wrong on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md); the text is repaired by its builder (a7d59 on fix/small-waiting or a612), then a second look -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): spec.md:130-157: cancel, second instance, damage, export, old songs, outside versions, what is no door
- [x] Scope is clearly bounded -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] Dependencies and assumptions identified -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] User scenarios cover primary flows -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [ ] Feature meets measurable outcomes defined in Success Criteria -> reader OO: open until a run on the final commit -> undecidable, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): gate 1 passed backlog.mg4350.ac01..ac14; SC-005 wants planted-fault runs, and work/plants/results.tsv has no line for 4350 -> now right (record builder, by hand): gate 1 (C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log) passed test_mg4350_recovery_every_door and backlog.mg4350.ac01..ac14; all eleven plants of quickstart.md are caught (C:/GIT/MidiGenesis-tmp/spec6-logs/kept-answers/plants-table.txt: no-start-mark, recovery-first, plan-text-lost, export-ends-open; plants-table-2.txt: export-silent, any-close, recover-read-only; plants-table-4.txt on a15c54a4f4: no-old-close, outside-version-silent, no-after-steps, no-direct-steps) -> reopened: reader VV (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-vv-verdicts.tsv) calls it undecidable (four plants of FR-008 do not exist yet), and in plants-table-2.txt recover-read-only also turned backlog.mg4350.ac10_outside_version_same_branch red with a test at its time limit, which SC-005 ("no other of this feature unless the list says so") does not allow; open
- [x] No implementation details leak into specification -> wrong on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md); the text is repaired by its builder (a7d59 on fix/small-waiting or a612), then a second look -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): as "No implementation details"

## Notes

- Boxes stay open for the reader's review (the lead, 2026-12-23).
