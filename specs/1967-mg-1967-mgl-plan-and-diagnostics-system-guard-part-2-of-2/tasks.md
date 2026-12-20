# Tasks: Section overrides produce the planned track activity (MG-1967)

**Input**: [plan.md](plan.md), [spec.md](spec.md), [contracts/section-activity.md](contracts/section-activity.md), [data-model.md](data-model.md)

## Phase 1: Setup

- [ ] T001 Confirm the arrangement cell fields (muted, density, params, energyStart) and the MG-3756 entry rule in src/mgl/arrangement.cpp and src/mgl/compiler.cpp

## Phase 2: Foundational

- [ ] T002 Declare ActivityCell ("planned: playing | silent; reason: \"\" | muted | not_in_sections | below_energy_entry; violation: \"\" | silent_cell_sounds | density_zero_sounds | density_not_thinned"), ActivityReport, sectionActivity, sectionActivityText, sectionActivityJson in include/midigenesis/mgl/section_activity.h

## Phase 3: User Story 1 - What the plan says plays is what plays (P1)

**Independent test**: `mgl.section_overrides`

- [ ] T003 [US1] Implement planned states from compileArrangement cells and the entry rule in src/mgl/section_activity.cpp
- [ ] T004 [US1] Implement realised counts (notes, onsets, carried) from the compiled song and the unthinned compile (every track and override DENSITY removed, same seed) in src/mgl/section_activity.cpp
- [ ] T005 [US1] Implement the FR-004 violations and the text and JSON forms in src/mgl/section_activity.cpp
- [ ] T006 [US1] Write tests/mgl/section_overrides_check.cpp (planted plans: MUTE, SECTIONS, ARRANGE ENERGY with energy_entry, DENSITY 0.5 and 0; a planted report with a sounding muted cell gives one silent_cell_sounds) and register mgl.section_overrides in tests/mgl/CMakeLists.txt

## Phase 4: Polish

- [ ] T007 Regenerate generated indexes that list public headers with their writers, if the new header is listed
- [ ] T008 Build mg_core_tests and run mgl.section_overrides

## Dependencies

T001 → T002 → T003 → T004 → T005 → T006 → T007 → T008.
