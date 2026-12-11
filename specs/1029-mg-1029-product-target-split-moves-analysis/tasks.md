# Tasks: Product target split and moves of analysis, midi, export and ai (MG-1029)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/checks.md, quickstart.md in
`specs/1029-mg-1029-product-target-split-moves-analysis/`

**Tests**: requested (FR-004, FR-008 checks with planted cases; byte, baseline and compatibility comparisons).

**Gate for implementation**: MG-1028 implemented and committed on this branch; the lead has merged the commit with
MG-1009's implementation (repeatable baseline driver). Builds and tests only through `cmake/build_token.cmake`
(tests `-DPOOL=test`), below-normal, `-j 8`, `ctest -j 4 --timeout 900`; reconfigure after every CMake file change;
binaries are copied out of the build folder before they are run or compared; no read of custody paths.

## Phase 1: Setup and baseline

- [x] T001 Merge the lead-named MG-1009 commit (commit at once), reconfigure, build agent-ninja-release; record the base commit in `specs/1029-mg-1029-product-target-split-moves-analysis/evidence/base.txt`
- [x] T002 Copy the product executables (built from `src/`) to `C:\GIT\MidiGenesis-tmp\mg-1028-1030-split\before\` and write `before.manifest` with `cmake -DMODE=write -P cmake/repro_manifest.cmake`; save `ninja -t commands` (evidence/commands-before.txt) and the mg_core member list (`lib /list`, evidence/members-before.txt)
- [x] T003 Run the MG-1009 repeatable baseline with the before binaries; save the record as evidence/baseline-before/
- [x] T004 Save the include graph with `mg_repo_check dep-graph --compile-commands build/windows-msvc-ninja/compile_commands.json --out <tmp>` (graph.tsv and summary.txt into evidence/include-graph-before/)

## Phase 2: Foundational (checks first)

- [x] T005 [P] Write `tests/governance/r8/module_edges.cmake` per contracts/checks.md (NEW fails, GONE warns, `module edges: OK <n> edges, <c> cycles recorded`, self-test 3 cases)
- [x] T006 [P] Write `tests/governance/r8/source_paths.cmake` per contracts/checks.md (literal missing or empty glob = STALE unless allowed; scan cmake/, tools/, tests/, scripts/, .github/, CMakeLists.txt; self-test 4 cases)
- [x] T007 Generate `tests/governance/r8/module-edges.tsv` from the base tree (columns `from	to	files	note`, `cycle` note on both rows of a cycle, `#` header with MG-1029 and the base commit) and write `tests/governance/r8/source-paths-allow.tsv` (columns `file	reference	reason`, planted paths only, each reason naming its test case)
- [x] T008 Append `governance.r8_module_edges`, `governance.r8_module_edges_selftest`, `governance.r8_source_paths`, `governance.r8_source_paths_selftest` to `tests/repo_check/batches/r8-g7.cmake` (LABELS governance, TIMEOUT 300); reconfigure; run the four: all pass at base

## Phase 3: User Story 1 - Named build units, product unchanged (P1)

**Goal**: four OBJECT units inside an unchanged mg_core. **Independent test**: byte-equal programs, equal members.

- [x] T009 [US1] In `src/CMakeLists.txt` (S6 only; the MG-1018 `mg_embed_resources(TARGET mg_core ...)` block, merged with G6, and the Qt-free checks untouched) remove analysis, midi, export, ai from the plain glob loop; add `mg_analysis`, `mg_midi`, `mg_export`, `mg_ai` OBJECT libraries with mg_core's include folders, `MIDIGENESIS_VERSION`, cxx_std_20, mg_platform usage and `mg_apply_flags`; build mg_core's source list in the old module order with `$<TARGET_OBJECTS:mg_<m>>` at each module's position; sources of each unit sorted by file name; update the module comment at the top of the file
- [x] T010 [US1] Reconfigure and build; compare `ninja -t commands` normalised (research R3) and the member list (folder parts stripped) with the baseline; if member order differs, stop and report per research R2 fallback
- [x] T011 [US1] Copy programs to `...\split\`, write the manifest and `MODE=compare` against before (expect `EQUAL`); save evidence/repro-compare-split.txt
- [x] T012 [US1] Record the forbidden-include negative from the `governance.r8_module_edges_selftest` log in evidence/negatives.txt (the missing-include negative is recorded in T016)

## Phase 4: User Story 2 - Capability folders (P1)

**Goal**: analysis and ai clusters moved; every consumer updated; blockers stay. **Independent test**: source_paths
and module_edges pass; frozen checks unchanged; compatibility tests pass.

- [x] T013 [US2] Run the consumer and blocker search of research R4 (literal paths, globs, folder scans, product string literals; `git grep` with `:!out`); write evidence/consumers.tsv (`file	line	reference	kind	action`) and evidence/blockers.tsv (`path	kind	record`, kind frozen|registration|product-text); remove blocked files from the move map
- [x] T014 [US2] Write evidence/move-map.tsv (`old	new	folder	blocker`) from data-model.md minus blockers; check no public header moves and no file moves twice
- [x] T015 [US2] Pure move commit: `git mv` the move-map files into `src/analysis/{album,stats,listening,adherence}/` and `src/ai/{provider,consent,keys}/` (no content edits; brief_adherence.cpp moves to `adherence/` unchanged here)
- [x] T016 [US2] Make the analysis and ai unit globs recursive (sorted by file name) in `src/CMakeLists.txt`; reconfigure and build once before fixing relative private includes in moved files: the build must fail on the stale include (missing-include negative, log appended to evidence/negatives.txt); then fix the includes
- [x] T017 [US2] Update every consumer row of evidence/consumers.tsv (for example `tests/r6/stats/r7/no_std_distributions.cmake` glob, `tests/r6/autonomy/album_duplicates/r6_album_duplicates.cmake`, comments in `tools/evidence/entries/e31.cpp`); review each folder-scan row and mark it updated or confirmed recursive
- [x] T018 [US2] Reconfigure, build; rerun T010/T011 comparisons against before (expect equal commands after path normalisation, equal members, `EQUAL` programs); save evidence/repro-compare-moves.txt
- [x] T019 [US2] Run `governance.r8_source_paths`, `governance.r8_module_edges`, the frozen-record checks (`governance.r6_seam_contract_frozen`, construct-levels frozen, corpus single reader, generator independence) and list the AC06 compatibility tests by name (project import, MGL goldens, CLI exit/help, MCP tool list; from `ctest -N`) in evidence/compat-tests.txt and run them
- [x] T020 [US2] Run the MG-1009 baseline with the after binaries; song hashes equal to baseline-before (evidence/baseline-after/)

## Phase 5: User Story 3 - Brief adherence split (P2)

**Goal**: three units, header unchanged. **Independent test**: adherence tests pass; no new include cycle.

- [x] T021 [US3] Split `src/analysis/adherence/brief_adherence.cpp` into `brief_parse.cpp` (lines 1-340), `adherence_instrument.cpp` (341-913), `attribute_verdicts.cpp` (914-1238); shared private helpers into `src/analysis/adherence/adherence_util.h` only where used by two units; public header `include/midigenesis/analysis/brief_adherence.h` unchanged; each file gets a one-paragraph intent comment
- [x] T022 [US3] Build; save include graph after (evidence/include-graph-after/) and compare: no new cycle, each unit includes the public header plus what it uses
- [x] T023 [US3] Run the adherence tests and evidence entries that call these functions (names from `ctest -N -R adherence|attribute|brief` recorded in evidence) and the baseline again (song hashes equal)
- [x] T024 [US3] Write evidence/timing-pending.md (no timing before Sat Dec 12 23:59 EST; planned MG-1008 samples and `timing-summary` comparison in a quiet window)

## Phase 6: Polish and validation

- [x] T025 Targeted tests (test token): `^(governance|docs)\.` plus `^(core|cli|mcp|evidence|research)\.` subsets touching analysis and ai, `-j 4 --timeout 900`; only EBR-007 expected to fail; log evidence/targeted.txt
- [x] T026 Confirm with `git diff --name-only` that no file of MG-1030 subsystems, tests layout, `docs/`, `specs/` history or the S12/S15/S16/S17 file contents changed (privacy.cpp pure move only)
- [x] T027 Run quickstart.md and tick tasks; commit "MG-1029 implement: ..." with the evidence

## Dependencies

T001..T004 -> T005..T008 -> US1 (T009..T012) -> US2 (T013..T020) -> US3 (T021..T024) -> T025..T027. The byte proof
(T018) precedes the cohesion split (T021) by design (spec FR-003).

## Parallel opportunities

T005/T006; consumer edits in T017 across independent files.

## Implementation strategy

MVP is US1 (units with byte-equal programs). US2 and US3 follow on the same branch before the report.

## Phase 7: Convergence

- [x] T028 Record the blocker kind `checked-doc` (a reference guide whose paths a guide-facts CTest checks, research-owned) as a pinned record in spec.md FR-006 and data-model.md blocker kinds, and name the research follow-up (update the guide paths, then move budget/online_offer/privacy/response_isolation) per FR-005/FR-006 (partial)

## Research rulings 2026-12-10 section 21 (a7 item 4; branch round8/r8-rulings-a5a7)

- [X] T029 Move `src/ai/budget.cpp` to `ai/keys`, `online_offer.cpp` and `response_isolation.cpp` to `ai/provider`, `privacy.cpp` to `ai/consent`, and in the same commit update the ruled cells ai-composer.md:321 and privacy-security.md:221, 222, 225, 226, 232, 233 path-only, the online_offer_check and redaction oracle comments, and the move-map, blockers and consumers evidence
- [X] T030 Run `docs.guide_ai_composer`, `docs.guide_privacy_security`, `docs.guide_facts_negative`, `governance.r8_source_paths`, `governance.r6_repo_check_helpers`, `governance.temp_leak` and the ai tests through the test token
