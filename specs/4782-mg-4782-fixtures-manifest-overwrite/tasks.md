# Tasks: MG-4782

**Input**: spec.md, plan.md, research.md, quickstart.md in this folder

**Tests**: required (builder rules 2026-12-25: a test and a plant per acceptance point). A task is ticked only from a build or test log.

## Phase 1: User Story 1 - An existing manifest is kept (P1)

- [ ] T001 [US1] In src/cli/studio/studio_theory_fixtures.cpp writeFiles (main has the check since MG-4755; here also when the system can't tell), before any write (dry runs included), refuse `studio.output.exists` when OUT/manifest.json exists (symlink_status) and --overwrite is not set (FR-001)
- [ ] T002 [US1] In src/cli/studio/studio_theory_fixtures.cpp the --overwrite description of write-manifest names manifest.json (FR-003)
- [ ] T003 [US1] In tests/theory/fixtures/theory_fixtures_check_cli.cmake: a manifest with known bytes in OUT -> refused, bytes kept, no dev file; dry run refused; with --overwrite written as today (US1 AS1-AS4)
- [ ] T004 [US1] Plant C:/GIT/MidiGenesis-tmp/w-4780/plants/4782-manifest-trunc.patch (no check) turns cli.r7_theory_fixtures red (US1 AS1)
- [ ] T005 [US1] Shared build (after the lead's yes): build midigenesis_ws midigenesis_studio_core; run cli.r7_theory_fixtures clean and with the plant

## Dependencies

- Code tasks before the test task of the same story; the plant after the test; the build after all code and plants.
- No [P] tasks: each story touches one or two files in sequence.

## Implementation Strategy

US1 is the whole MVP.
