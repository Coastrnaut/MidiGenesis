# Tasks: Construct-validity statistics toolkit (MG-718, R6-146)

**Input**: spec.md, plan.md, data-model.md, contracts/toolkit.md, research.md, quickstart.md
**Tests**: required (test-first); named tests `governance.r6_construct_stats`, `governance.r6_mtmm_stats`.

## Phase 1: Setup

- [X] T001 Register governance.r6_construct_stats (`--part construct`) and governance.r6_mtmm_stats (`--part mtmm`) running `python -I tests/r6/metamorphic/stats/test_construct_stats.py --evidence .autonomy/evidence/MG-718/<part>-selftest.json` in tests/governance/CMakeLists.txt; add test_construct_stats.py to tests/r6/end_user_paths/honesty-reasons.json

## Phase 2: Foundational

- [X] T002 Write tests/r6/metamorphic/stats/expected.json: small tables (known groups with ties, graded levels with a violation and a dead zone, a 3x3 correlation table with hand-computed linkage, matrices with known eigenvalues, a 2-trait x 2-method MTMM table, studio levels/matrix JSON excerpts) with each hand-computed value and its derivation

## Phase 3: User Story 1 - Known groups and graded levels (P1)

- [X] T003 [US1] Tests first (part construct) in tests/r6/metamorphic/stats/test_construct_stats.py: AUC (ties one half) and Cliff's delta equal to the hand values with intervals of n songs and n values; monotonicity rho, violation count and dead zones equal to the hand values; a constant metric gives AUC 0.5, delta 0, rho not estimable with a reason, every adjacent pair a dead zone; `levels_rows` reads the studio levels excerpt
- [X] T004 [US1] Implement `auc_mann_whitney`, `cliffs_delta`, `known_groups`, `monotonicity`, `levels_rows` in scripts/experiments/stats.py (song-cluster bootstrap through `cluster_bootstrap_ci`, Spearman through `spearman`)

## Phase 4: User Story 2 - Redundancy and the effective number (P1)

- [X] T005 [US2] Tests first (part construct): Jacobi eigenvalues of known matrices within 1e-9; k identical metrics -> participation ratio 1, Kaiser 1, clusters 1; k orthogonal metrics (zero sample Spearman by construction) -> ratio k within 1e-9, clusters k; average-linkage merge order and heights equal to the hand values; pairwise deletion counts; a metric unknown on more than 20% of songs and a constant metric excluded and listed; `matrix_table` reads the studio matrix excerpt; the effective-number interval row has n_clusters = songs and two runs give identical rows (FR-010)
- [X] T006 [US2] Implement `pearson_r`, `correlation_matrix`, `jacobi_eigenvalues`, `average_linkage`, `clusters_at`, `effective_number`, `effective_number_ci`, `matrix_table` in scripts/experiments/stats.py

## Phase 5: User Story 3 - MTMM (P2)

- [X] T007 [US3] Tests first (part mtmm): convergent, heterotrait-monomethod and heterotrait-heteromethod means and the Campbell-Fiske criterion counts equal to the hand values; criterion 4 not estimable below 3 traits; `song_means` averages a song's seed and family rows
- [X] T008 [US3] Implement `song_means` and `mtmm` in scripts/experiments/stats.py

## Phase 6: User Story 4 - One definition (P1)

- [X] T009 [US4] Tests (both parts): every top-level function of stats.py (entry points `main`/`*_main` aside) defined nowhere else under scripts/experiments/; a planted copy of `cliffs_delta` in a temporary tree is reported; the toolkit section calls `cluster_bootstrap_ci` and `spearman` and defines no bootstrap loop of its own

## Phase 7: Polish

- [X] T010 README paragraph in scripts/experiments/README.md; `cmake -DCHECK_PINS=ON -P cmake/goldens_update.cmake` OK
- [ ] T011 Count check `ctest -N -R "^(governance\.r6_construct_stats|governance\.r6_mtmm_stats)"` = 2; run both and governance.r6_stats_* green
- [ ] T012 Evidence under .autonomy/evidence/MG-718/; `grep -c "\- \[ \]" specs/718-*/checklists/*.md` prints 0

## Dependencies

T001-T002 first; US1, US2, US3 independent after T002 (same files, so serial); US4 after the functions exist; polish last.

## Implementation strategy

MVP = US1 + US2 (the E43/E44 primaries); then MTMM; then the definition scan.
