# Tasks: MG-1467 section texture trace

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/section-texture.md](contracts/section-texture.md)

## Phase 1: Setup

- [ ] T001 Declare `SectionTexture`, `PartTrajectory`, `sectionTexture`, `partTrajectories`, `sectionTextureText` and `partTrajectoryText` in include/midigenesis/analysis/section_texture.h ("count == roles.size()"; lists in TrackRole order)

## Phase 2: User Story 1 - Roles entering and leaving per section (P1)

Independent test: `backlog.cap_0144.ac01_trace_role_entrie_exit_section`.

- [ ] T002 [US1] Implement the sounding rule (overlap; zero-length notes sound where they start), `sectionTexture` and `sectionTextureText` in src/analysis/section_texture.cpp
- [ ] T003 [US1] Write part `texture` of tests/core_standalone/section_texture_check.cpp: planted A (drums, bass, pad) / B (drums, bass, strings) / C (nothing) / D (bass); counts, entries, exits, the ringing pad note case and the text line with count beside +/- lists

## Phase 3: User Story 2 - Part trajectories (P2)

Independent test: `backlog.cap_0166.ac01_show_entering_dropped_voice`.

- [ ] T004 [US2] Implement `partTrajectories` and `partTrajectoryText` in src/analysis/section_texture.cpp
- [ ] T005 [US2] Write part `trajectory` of tests/core_standalone/section_texture_check.cpp: pad enters at A and drops at B; strings enter at B, drop at C; bass returns at D (two entries, one drop); an empty part is all silent; the text marks

## Phase 4: Polish

- [ ] T006 Register both tests in tests/analysis/CMakeLists.txt (mg_core_tests, PASS_REGULAR_EXPRESSION "section_texture_check: OK", TIMEOUT 300)
- [ ] T007 Reconfigure (new globbed files), build through the build token and run `-R "^backlog\.cap_(0144|0166)\."`

## Dependencies

T001 → T002 → T004; T003/T005 after T001; T006 → T007.
