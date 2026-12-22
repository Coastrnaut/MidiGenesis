# Tasks: Album continuity percentiles (MG-1880)

**Input**: plan.md, spec.md, data-model.md, contracts/album-sequence-continuity.md

## Phase 1: Setup

- [ ] T001 Register mode `continuity:album_continuity_percentile` in the G147 foreach of tests/core/CMakeLists.txt and add its row to tests/governance/gate_core_step/core-step-dropped-tests.tsv

## Phase 2: Foundational

- [ ] T002 Core report in include/midigenesis/analysis/album_continuity.h and src/analysis/album/album_continuity.cpp: schema `mg.album.continuity/1`; pair values from measureSeam under a default PairRelation; controls walked as albumSequence (exhaustive up to exactLimit "8", else RandomStream(seed).substream("album-sequence") shuffles of the identity, samples "100000"); row value "mean over the order's adjacent joins with a value", null when none; percentile "100 x (lower + half of the other equal) / controls with a defined value", null below two controls; JSON per data-model.md

## Phase 3: User Story 1 (P1)

- [ ] T003 [US1] Flag `--continuity` in src/cli/studio/studio_album_sequence.cpp: param, catalog output member `continuity`, result member only with the flag (byte-identical without), no seam pattern literals in the file
- [ ] T004 [US1] Test mode `continuity` in tests/cli/studio/album_g147/album_g147_check.cpp: independent recomputation over all orders of 3- and 4-track albums from the pair values; planted (one control order; a different control set) rejected; sampled 9-track album reproducible for the seed; no member without the flag
- [ ] T005 [US1] Build mg_core_tests through the token and run cli.studio.album_continuity_percentile, cli.r6_album_sequence and core.r6_album_sequence

## Phase 4: Polish

- [ ] T006 Regenerate catalogues (cmake/regen_generated.cmake) and run governance.interface_index, governance.r6_seam_contract_frozen and core.r6_studio_catalog_schema

## Dependencies

T001, T002 -> T003 -> T004 -> T005 -> T006. MVP = all (one story).
