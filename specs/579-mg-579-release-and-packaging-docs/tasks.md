# Tasks: MG-579 Release and packaging docs

**Input**: Design documents from `specs/579-mg-579-release-and-packaging-docs/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/cli.md, quickstart.md

Tests requested (constitution V): the checker and its self-test are written and run red before the documents change.

## Phase 1: Setup

- [X] T001 Create `.autonomy/evidence/MG-579/` with `source-revision.txt`

## Phase 2: Foundational (tests first)

- [X] T002 Write `scripts/release_docs_check.py` rules (Qt modules from build files, OD-1..OD-5 words, owner-only checks section, forbidden claims gated by ledger sub-gates, README required/stale phrases, no e-mail) and `--self-test` with planted defects
- [X] T003 Run the checker on the current tree (no packaging.md, stale README): save the failing output as `.autonomy/evidence/MG-579/red-phase.log`

## Phase 3: User Story 1 - package contents (P1)

- [X] T004 [US1] Write `docs/release/packaging.md` sections: build (install, cpack ZIP), layout, executables, Qt modules table (shipped: Core, Gui, Widgets, Network, Multimedia, Sql, Concurrent; optional: OpenGL, OpenGLWidgets; test-only: Test, GuiPrivate), runtime files, never-shipped items, known gaps (workspace CLI and MCP server not installed), pre-release re-check commands
- [X] T005 [P] [US1] Update `docs/guides/build.md` module row and package section pointer to `docs/release/packaging.md`

## Phase 4: User Story 2 - legal holds (P1)

- [X] T006 [US2] Add the owner decisions section (OD-1 written offer via a GitHub repository issue; OD-2 verify, then ship, with the Microsoft servicing caveat S971; OD-3 open; OD-4 hold; OD-5 tested example) in `docs/release/packaging.md`
- [X] T007 [P] [US2] Round 3 amendment (optional OpenGL modules linked by MG-429) in `docs/licenses/packaging-review.md` and `docs/licenses/review-register.md`

## Phase 5: User Story 3 - owner-only checks separated (P1)

- [X] T008 [US3] Add `## Owner-only checks` table (clean VM via `scripts/owner/hyperv-clean-vm.ps1`, Windows Sandbox procedure, power cut, MIDI devices `scripts/owner/midi-device-check.ps1`, GPU `scripts/owner/gpu-console-check.ps1`, speakers, Narrator) with ledger sub-gates and owner-pending states in `docs/release/packaging.md`

## Phase 6: User Story 4 - README accuracy (P1)

- [X] T009 [US4] Correct `README.md`: research preview, actual Round 3 status, release HOLD, REAPER observed, CI pointer, links to packaging, release readiness and Round 3 guides

## Phase 7: Polish

- [X] T010 Register `governance.release_docs` and `governance.release_docs_negative` in `tests/CMakeLists.txt`
- [X] T011 [P] Sources S970..S972 in `docs/research/sources.json`, `docs/research/source-register.md`, `docs/round3/research/research-review.md`; research note `docs/round3/research/mg-579-release-and-packaging-docs.md`; run `python -I scripts/research_check.py`
- [X] T012 Run the checker, self-test, docs link check and `ctest --preset windows-msvc-release -R "^(governance|docs)\."`; save logs and README in `.autonomy/evidence/MG-579/`

## Optional real validation (owner, separate)

- Clean Windows VM install and launch, distribution rights (OD-3), devices, speakers: owner-only; not performed here.

## Dependencies

T001 -> T002 -> T003 -> US1..US4 (documents) -> T010..T012.
