# Specification Quality Checklist: Small messages that report less than happened (MG-4264)

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] No implementation details (languages, frameworks, APIs) -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] Focused on user value and business needs -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] Written for non-technical stakeholders -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] All mandatory sections completed -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] Requirements are testable and unambiguous -> right on the independent reader's whole reading of spec.md at 68740bde79 (C:/GIT/MidiGenesis-tmp/closeout/reads-night-2.md section 31b); before that -> wrong on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md); the text is repaired by its builder (a7d59 on fix/small-waiting or a612), then a second look -> wrong, reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv): the Assumptions excluded words for instruments "the program knows", but US3 lists "violin", which the program knows (instrument_requests.cpp:29); the real rule (brief.cpp unusedBriefWords) is now in the Assumptions and FR-004; open for a second look -> wrong, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv row 9): repaired with its sentence; open until a reader has seen the repair
- [x] Success criteria are measurable -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] Success criteria are technology-agnostic (no implementation details) -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] All acceptance scenarios are defined -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] Edge cases are identified -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] Scope is clearly bounded -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] Dependencies and assumptions identified -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] User scenarios cover primary flows -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] Feature meets measurable outcomes defined in Success Criteria -> right on the independent reader (C:/GIT/MidiGenesis-tmp/closeout/reads-night-2.md section 31b): SC-001 cli.small_messages no. 4401 and backlog.mg_4264.left_out_tracks_are_named no. 5711 Passed in gate 37 (run 20261231T091106Z at 68740bde79); SC-002 C:/GIT/MidiGenesis-tmp/spec-handover/red-4264-old-program-g16.log:84-85; SC-003 mg4264-before-compare-run.log there: 11 files and all exit codes equal; seven replies differ, the diff files were not kept, the absence checks of cli.small_messages show that nothing of this feature is added; before that -> reader OO: open until a run on the final commit -> undecidable, reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv): SC-001 shown (#3212, #4319); SC-002 "fails on the program of before" (T016) and SC-003 byte comparison (T018) have no log
- [x] No implementation details leak into specification -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)

## Notes

- The boxes stay open for an independent reader. The names of the commands are product names, not implementation details.
