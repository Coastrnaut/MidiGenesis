# Specification Quality Checklist: An edit made while a background save runs is never thrown away

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] No implementation details (languages, frameworks, APIs) -> right, reader HH at 0be85dc972, C:/GIT/MidiGenesis-tmp/rechecks/read-hh-lost-work.md
- [x] Focused on user value and business needs (right, reader HH at 0be85dc972, C:/GIT/MidiGenesis-tmp/rechecks/read-hh-lost-work.md)
- [x] Written for non-technical stakeholders (right, reader HH at 0be85dc972, C:/GIT/MidiGenesis-tmp/rechecks/read-hh-lost-work.md)
- [x] All mandatory sections completed (right, reader HH at 0be85dc972, C:/GIT/MidiGenesis-tmp/rechecks/read-hh-lost-work.md)

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain (right, reader HH at 0be85dc972, C:/GIT/MidiGenesis-tmp/rechecks/read-hh-lost-work.md)
- [x] Requirements are testable and unambiguous (right, reader HH at 0be85dc972, C:/GIT/MidiGenesis-tmp/rechecks/read-hh-lost-work.md)
- [x] Success criteria are measurable (right, reader HH at 0be85dc972, C:/GIT/MidiGenesis-tmp/rechecks/read-hh-lost-work.md)
- [x] Success criteria are technology-agnostic (no implementation details) -> right, reader HH at 0be85dc972, C:/GIT/MidiGenesis-tmp/rechecks/read-hh-lost-work.md
- [x] All acceptance scenarios are defined (wrong, reader HH at 0be85dc972, C:/GIT/MidiGenesis-tmp/rechecks/read-hh-lost-work.md: US1 scenario 1 cannot happen any more, locked notes are refused where the edit is made (MG-3931, document.cpp:453, :474); correction in HH) -> repaired as reader HH wrote (5a9a1d3e3d); open for a second look -> right on second look, reader GG round 2 at 96d06b42c9, C:/GIT/MidiGenesis-tmp/rechecks/read-gg-repairs-2.md: US1 sc. 1, SC-001, SC-002 and "Refused" fit the code (test_studio_autosave.cpp:183)
- [x] Edge cases are identified (right, reader HH at 0be85dc972, C:/GIT/MidiGenesis-tmp/rechecks/read-hh-lost-work.md) -> wrong on second look, reader GG round 2 at 96d06b42c9, C:/GIT/MidiGenesis-tmp/rechecks/read-gg-repairs-2.md: the first edge case (spec.md:101-102) still used locked notes; repaired in cf0460ec29 (a pitch that MIDI doesn't have); open for a further look -> right on reader GG round 2 at 598f8f157d, C:/GIT/MidiGenesis-tmp/rechecks/read-gg-repairs-2.md; I read professional.md:159-174, spec.md:100-102 and autosave.cpp:366-390 myself
- [x] Scope is clearly bounded (right, reader HH at 0be85dc972, C:/GIT/MidiGenesis-tmp/rechecks/read-hh-lost-work.md)
- [x] Dependencies and assumptions identified (right, reader HH at 0be85dc972, C:/GIT/MidiGenesis-tmp/rechecks/read-hh-lost-work.md)

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria (right, reader HH at 0be85dc972, C:/GIT/MidiGenesis-tmp/rechecks/read-hh-lost-work.md)
- [x] User scenarios cover primary flows (right, reader HH at 0be85dc972, C:/GIT/MidiGenesis-tmp/rechecks/read-hh-lost-work.md)
- [X] Feature meets measurable outcomes defined in Success Criteria (reader HH at 0be85dc972, C:/GIT/MidiGenesis-tmp/rechecks/read-hh-lost-work.md: SC-001 to SC-004 have tests, SC-005 shown (slot6-4265-red.log); needs a run on the merged code) (reader acc0, 2026-12-23: undecidable until the build and test log of the group-2 branch) (gate 4c review 2026-12-25: outside reader: core.mg4265_newer_edits, test_studio_autosave, test_fault_edit_race, core.workspace_autosave_standalone passed in gate 4c test-product.log on the merged code (SC-001..SC-004); SC-005 red log slot6-4265-red.log)
- [x] No implementation details leak into specification (right, reader HH at 0be85dc972, C:/GIT/MidiGenesis-tmp/rechecks/read-hh-lost-work.md)
- [x] Which public page names this behaviour, and does it change with this feature? (wrong, reader HH at 0be85dc972, C:/GIT/MidiGenesis-tmp/rechecks/read-hh-lost-work.md: as CHK021) -> repaired as reader HH wrote (5a9a1d3e3d); open for a second look -> as CHK021 (GG round 2): the automatic-save line corrected with GG's words; open for a further look -> right on reader GG round 2 at 598f8f157d, C:/GIT/MidiGenesis-tmp/rechecks/read-gg-repairs-2.md; I read professional.md:159-174, spec.md:100-102 and autosave.cpp:366-390 myself

## Notes

- Boxes are left open for an independent reader (rule of 2026-12-22). The author checked the text against each item and found nothing to change.
