# Tasks: `studio lab seam-table` (MG-921)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/seam-table-cli.md, quickstart.md
**Tests**: required by the spec (SC-005: `core.r7_seam_table`, `cli.r7_seam_table`, `core.r7_seam_table_mg766_null`).

## Phase 1: Setup

- [ ] T001 Add core.r7_seam_table, core.r7_seam_table_mg766_null and cli.r7_seam_table to tests/r7/analysis_outputs/analysis_outputs.cmake

## Phase 2: Foundational

- [ ] T002 Reuse the MG-920 SMF view (include/midigenesis/analysis/smf_view.h: readSmf, barOf as e17 bar_of) and PySum (include/midigenesis/analysis/py_sum.h); no new reader

## Phase 3: User Story 1 - seam rows and checks per seed (P1)

**Goal**: records equal e17. **Independent test**: `cli.r7_seam_table` oracle cases.

- [ ] T003 [US1] Port e17 realise (record fields), boundary_rows (hit only for PAC/IAC/HC, defined, SMF density with the 1e-9 cross-check and density_problems), density and seed_values (CPython sum) to src/analysis/seam_table.cpp as seamTableRecord, declared in include/midigenesis/analysis/seam_table.h with kSeamTableSchema and the C14 reason kSeamTableNoMg766Check; sep1 from cadence_voice_separation (C21)
- [ ] T004 [US1] Command `lab seam-table` (--input MGL plan, --seeds 1..64 unique positive, --mode default|boundary-aware; two readLegacy realisations per seed; plan file name and sha256; mg766_check block; catalog row with exit codes 0 1 2 3 5, closed param schema with seeds and mode required, output schema, side effect read, base revision none, example) in src/cli/studio_lab_seam_table.cpp; register in src/cli/studio_core.h and src/cli/studio_commands.cpp
- [ ] T005 [US1] Core tests on an inline plan: rows per boundary, independent density count, realisation checks (humanised, grooved, differing default realisation), summary, determinism (core.r7_seam_table) and the C14 null for boundary-aware records (core.r7_seam_table_mg766_null) in tests/r7/analysis_outputs/seam_table_check.cpp
- [ ] T006 [US1] Equivalence: run the unchanged e17 realise and seed_values through the real studio on pop, rock, trap at seeds 11, 12 in both modes, pin tests/fixtures/r7/seam_table/oracle.json, and record the per-field comparison (sep1 as the C21 difference) and the proposed path-map row in specs/921-mg-921-studio-lab-seam-table/equivalence.md
- [ ] T007 [US1] CLI test: condition-9 key presence on real analyze --all and snapshot output, record smf_sha256 equals the snapshot file, oracle comparison, C14 null for boundary-aware, determinism across runs and hosts, in tests/r7/analysis_outputs/seam_table_cli.cmake

## Phase 4: User Story 2 - refusals (P2)

- [ ] T008 [US2] CLI cases: no --input, .mid input, no/bad/repeated seeds, bad mode in tests/r7/analysis_outputs/seam_table_cli.cmake

## Phase 5: Polish

- [ ] T009 Regenerate the command catalog, studio action audit and studio client api block with `cmake -DREASON=... -DCLASS=catalogs -P cmake/goldens_update.cmake`
- [ ] T010 Confirm scripts/experiments/e17 unchanged (FR-014), governance.r6_seam_contract_frozen still passes with an unchanged allow list (FR-010), the command writes nothing (FR-009); build Release and run `ctest -R "^(core\.r7_seam_table|cli\.r7_seam_table|core\.r7_seam_table_mg766_null)$"`; the full Release ctest runs once for the group after the final `git merge main`

## Requirement coverage

FR-001 T004, T007; FR-002 T003, T005, T006; FR-003 T003, T005; FR-004 T003, T006; FR-005 T003, T005, T007; FR-006 T003, T006;
FR-007 T004, T009; FR-008 T004, T007; FR-009 T010; FR-010 T003, T010; FR-011 T005-T007; FR-012 T006; FR-013 T007; FR-014 T010.
SC-001 T006, T007; SC-002 T005; SC-003 T005, T007; SC-004 T008; SC-005 T010.

## Dependencies

T002 before T003; T003 before T004-T005; T004 before T006-T008; T009 after T004; T010 last.

## Implementation strategy

MVP = US1 (T001-T007); US2 adds refusal cases; polish regenerates catalogs.
