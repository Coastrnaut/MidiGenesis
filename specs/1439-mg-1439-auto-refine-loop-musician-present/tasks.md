# Tasks: tension-rank toward a drawn curve (MG-1439)

## Phase 1: Setup

- [ ] T001 Confirm touched files are outside other slots (new analysis/tension_rank files, a new CLI file, one dispatch line in src/cli/main.cpp, src/CMakeLists.txt source lists, docs/cli/README.md, tests)

## Phase 2: Foundational

- [ ] T002 Declare TensionRankRow ("rank: 1-based; JSON null when unranked"), TensionRanking, rankByTensionCurve and tensionRankJson (schema midigenesis.tension_rank/1, 4-decimal rounding) in include/midigenesis/analysis/tension_rank.h

## Phase 3: User Story 1 - rank toward the drawn curve (P1)

**Independent test**: `backlog.cap_0126.ac01_draw_target_tension_curve_bar`

- [ ] T003 [US1] Implement distance (mean absolute difference over bars with both values), stable ranking, unranked rows ("no bar of the curve has pitched notes"), per-candidate and pooled Pearson tension-density correlation (undefined below 3 bars or zero variance, label "not a quality measure") and the note in src/analysis/tension_rank.cpp; add it to the mg_analysis sources in src/CMakeLists.txt
- [ ] T004 [US1] Add `midigenesis tension-rank --curve V,... FILE...` in src/cli/tension_rank_cli.cpp (curve 1..512 values in [0,1], 1..32 candidates; exits 2/3/4), dispatch it from src/cli/main.cpp and list it in the midigenesis sources in src/CMakeLists.txt
- [ ] T005 [US1] Write tests/core_standalone/tension_rank_check.cpp (planted rising and falling candidates; ranks flip with the curve; ties stable; unranked; undefined correlation; writes the candidates as .mgproj into WORK) and tests/cli/tension_rank.cmake (runs the check, then the CLI with both curves and bad inputs); register `backlog.cap_0126.ac01_draw_target_tension_curve_bar` in tests/adherence.cmake

## Phase 4: Polish

- [ ] T006 Document the command in docs/cli/README.md (command table row and a section); regenerate generated indexes if a governance check lists CLI verbs
- [ ] T007 Run the new test

## Dependencies

T002 → T003 → T004 → T005 → T007; T006 after T004.
