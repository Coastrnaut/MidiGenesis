# Tasks: Factory extra checks (MG-3671)

- [x] T001 Add `ExpandOptions::writtenGrid` in include/midigenesis/mgl/chart.h and honour it in src/mgl/chart_expand.cpp (FR-001)
- [x] T002 [P] [US1] Bend reset guard on SMF bytes in src/analysis/factory_extra.cpp (FR-004)
- [x] T003 [P] [US2] Unisons from the delivered and written-grid builds in src/analysis/factory_extra.cpp (FR-002)
- [x] T004 [P] [US3] Answers from pattern names in src/analysis/factory_extra.cpp (FR-003)
- [x] T005 Record `extras` and the `factory.bend_reset` hold in src/orchestration/factory_post.cpp (FR-005)
- [x] T006 Unit cases bend, unisons, answers in tests/analysis/factory_extra_check.cpp; register in tests/analysis/CMakeLists.txt (FR-006)
- [x] T007 CLI check of `extras` in tests/cli/factory_post.cmake
- [x] T008 Build Release; run `^analysis\.factory_(judge|extra)|^cli\.factory_post$|^cli\.chart|^mcp\.chart_cli_parity$|^mgl\.chart`
