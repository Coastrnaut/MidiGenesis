# Tasks: Moves of generators, orchestration, cli and mcp, and the beginner walkthrough (MG-1030)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/checks.md, quickstart.md in
`specs/1030-mg-1030-moves-generators-orchestration-cli-mcp/`

**Tests**: requested (extended stale-path check with a planted case; byte, baseline, guard and suite runs).

**Gate**: MG-1029 implemented and committed on this branch. Builds and tests only through `cmake/build_token.cmake`
(tests `-DPOOL=test`), below-normal, `-j 8`, `ctest -j 4 --timeout 900`; reconfigure after every CMake change; copy
binaries out before running or comparing them; no custody paths.

## Phase 1: Setup and baseline

- [x] T001 Copy the programs built at the MG-1029 head to `C:\GIT\MidiGenesis-tmp\mg-1028-1030-split\before-1030\`, write the manifest (`cmake -DMODE=write -P cmake/repro_manifest.cmake`), save `ninja -t commands` and the member lists of mg_core, mg_mcp and mg_studio_cli into `specs/1030-mg-1030-moves-generators-orchestration-cli-mcp/evidence/`; reuse MG-1029's baseline-after record as baseline-before

## Phase 2: Foundational (check first)

- [x] T002 Extend `tests/governance/r8/source_paths.cmake` to the subsystems `analysis ai midi export generators orchestration cli mcp` and add the planted `src/cli/studio/x.cpp` self-test case (`source paths self-test: OK (5 cases)`); add the repo_check planted paths of research R2 to `tests/governance/r8/source-paths-allow.tsv` (`file	reference	reason`)
- [x] T003 Run `governance.r8_source_paths`, its self-test and `governance.r8_module_edges`: all pass before any move

## Phase 3: User Story 1 - Units, product unchanged (P1)

**Goal**: generators and orchestration as OBJECT units in mg_core. **Independent test**: programs equal, members equal.

- [x] T004 [US1] In `src/CMakeLists.txt` (S6; leave the link-rule checks and the MG-1018 `mg_embed_resources` block untouched) move generators and orchestration from the plain module glob to `mg_generators` and `mg_orchestration` OBJECT units built like MG-1029's units and placed at their old position in mg_core
- [x] T005 [US1] Reconfigure, build; compare normalised commands, member lists and the program manifest against before-1030 (`EQUAL`); save evidence/repro-compare-units.txt

## Phase 4: User Story 2 - Capability folders (P1)

**Goal**: move map applied, consumers updated, targets unchanged. **Independent test**: checks, guards and suites pass;
programs equal.

- [x] T006 [US2] Re-run the consumer and blocker search of research R2 on the current tree (literal paths, globs, folder scans, product text, other groups' owned files, `scripts/experiments` inputs); write evidence/consumers.tsv and evidence/blockers.tsv (MG-1029 formats; blocker kind frozen|registration|product-text|owner|experiment-input)
- [x] T007 [US2] Write evidence/move-map.tsv from data-model.md minus blockers; clusters keep 2 or more files or are dropped; no public header moves
- [x] T008 [US2] Pure move commit with `git mv` into `src/generators/{engines,textures}/`, `src/orchestration/{specialists,autonomy,candidates,tasks,roles,variants}/`, `src/cli/studio/` (all `studio_*` files and `studio_sources.cmake`), `src/mcp/{tools,protocol}/`; `src/mcp/studio/`, `src/generators/edit.cpp` and `src/cli/main.cpp` untouched
- [x] T009 [US2] Update source lists: unit globs over their subfolders sorted by file name; mg_mcp lists `mcp/*.cpp`, `mcp/tools/*.cpp`, `mcp/protocol/*.cpp` (never `mcp/studio`) sorted by file name; `src/cli/studio/studio_sources.cmake` globs its own folder and `../../mcp/studio`, keeps the host-main exclusion; `src/CMakeLists.txt` includes `cli/studio/studio_sources.cmake` and lists `cli/studio/studio_core.h`; `midigenesis_studio_core` uses `cli/studio/studio_core_host_main.cpp`
- [x] T010 [US2] Reconfigure and build once before fixing private relative includes (record the expected failures in evidence/negatives.txt), then fix the includes in moved files
- [x] T011 [US2] Update every consumer row (for example `tests/r6/seams/seam_contract_frozen.cmake` allow list paths, `tests/r6/boundary_*/heldout_check.cmake`, `tests/governance/r7/corpus_single_reader_test.cmake`, `tests/cli/CMakeLists.txt`, `tests/cli/studio/validity/r6_validity_outcomes.cmake`, `tests/r6/autonomy/**`, `tests/r6/e*/test_*_entry.py`, `tests/unit/test_mcp_inspection.cpp`, comments in `tools/evidence/entries/*.cpp`, `tests/r6/critique/counterfactual/README.md`); each folder-scan row reviewed and marked
- [x] T012 [US2] Build; compare commands, member lists (folder parts stripped) and programs against before-1030 (`EQUAL`); baseline song hashes equal; save evidence
- [x] T013 [US2] Run `governance.r8_source_paths`, `governance.r8_module_edges`, the guards (`seam|heldout|corpus_single_reader|never_promotes|dependency_direction|album_duplicates|validity|catalog`) and the architecture check; list the AC06 compatibility tests by name in evidence/compat-tests.txt and run them
- [x] T014 [US2] Write evidence/shared-files.md with the final paths of S13 (`src/generators/edit.cpp`), S14 (`src/orchestration/variants/variant_jobs.cpp`) and S20 (`src/cli/main.cpp`) for the lead and successors

## Phase 5: User Story 3 - Beginner walkthrough (P2)

**Goal**: AC05 notes from a reviewer without context. **Independent test**: 4 stages and the error path located; all
findings dispositioned.

- [x] T015 [US3] Write `evidence/walkthrough-prompt.md`: trace a scoped regeneration request that touches a locked track (refusal at the lock check) and its success path through validation, lock check, candidate and commit, starting only from the user-visible studio/MCP regeneration commands; name file and function per stage, the error returned, and anything hard to find (hidden state, indirection, misleading names); no file or function names in the prompt
- [x] T016 [US3] Start a fresh agent (no conversation context, read-only, repository at the post-move commit) with only the prompt; save its answer verbatim to `evidence/walkthrough-notes.md`; if the implementing agent cannot start one, it hands the prompt and commit to the lead, who starts it, and the feature waits at this task
- [x] T017 [US3] Write `evidence/walkthrough-dispositions.tsv` (`finding	kind	disposition	owner`, kind hidden-state|indirection|naming|other, disposition fixed-comment|fixed-doc|follow-up); follow-ups for `edit.cpp` behaviour name MG-1059
- [x] T018 [US3] Apply the comment/documentation fixes in one commit; rebuild and re-run the program comparison (`EQUAL`)

## Phase 6: Polish and validation

- [x] T019 Targeted tests (test token): `^(governance|docs)\.`, `^(cli|mcp|studio)\.` and the touched-area tests, `-j 4 --timeout 900`; only EBR-007 expected to fail; log evidence/targeted.txt
- [x] T020 Confirm with `git diff --name-only` that no frozen record, `docs/` history, `specs/` history, S13b file or `scripts/experiments` input changed
- [x] T021 Run quickstart.md, tick tasks, commit "MG-1030 implement: ..." with the evidence

## Dependencies

T001 -> T002..T003 -> US1 (T004..T005) -> US2 (T006..T014) -> US3 (T015..T018) -> T019..T021.

## Parallel opportunities

Consumer edits in T011 across independent files; T015 can be drafted during US2.

## Implementation strategy

MVP is US1+US2 (they unblock S13/S14/S20 successors); US3 follows on the same branch before the report.

## Phase 7: Convergence

- [x] T022 Write evidence/stay-list.tsv naming every source of src/generators, src/orchestration, src/cli and src/mcp that is not in a capability folder with its reason (cluster not moved, no cluster, legacy CLI, mcp/studio, blocker), and add the orchestration critique_check family to blockers.tsv as experiment-input (scripts/experiments/critique_templates.json) per SC-003/FR-005 (partial)
- [x] T023 State in spec.md FR-002 and SC-001 that equality uses the MG-1029 method including its listed non-code causes (anonymous-namespace path tokens, /Brepro fields; 0 other bytes) per FR-002/SC-001 (partial)
- [x] T024 Name the checked-doc blocker kind (a research-owned reference document whose source paths a CTest verifies) as a pinned record in spec.md FR-005 and data-model.md per FR-005 (partial)

## Research rulings 2026-12-10 section 21 (a7 item 4; branch round8/r8-rulings-a5a7)

- [X] T025 Move the `orchestration/roles` (7 files) and `orchestration/tasks` (5 files) clusters and in the same commit update the ruled cells ai-composer.md:305, 307, 317, 318 path-only, ranking.md:89 (already stale: `src/mcp/tools/evolution_tools.cpp`), the `governance.r8_regex_census` reviewed-files argument, and the move-map, blockers and stay-list evidence
- [X] T026 Move the `cli/studio` cluster (every `src/cli/studio_*.cpp` and `.h` and `studio_sources.cmake`) with the path-only `docs/lab/reference/cli/parity-map.json` diff (no call token, seam classification or exemption change) and the regenerated `parity-report.md` in the same commit
- [X] T027 Run the guide-facts, source-paths, regex-census and orchestration tests through the test token
