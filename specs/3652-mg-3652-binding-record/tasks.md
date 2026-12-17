# Tasks: Binding record mg.binding/1 (MG-3652)

- [x] T001 [US2] `BindingCheckOptions`, `checkBinding` in include/midigenesis/orchestration/factory_post.h and src/orchestration/factory_post.cpp (FR-001, FR-002, FR-004)
- [x] T002 [US2] Post-step `--binding` uses checkBinding with the mapping of the clarifications in src/orchestration/factory_post.cpp (FR-005)
- [x] T003 [US2] `factory binding-check` in src/cli/factory_post_cli.cpp (contract)
- [x] T004 [US2] tests/cli/factory_binding.cmake (match passes; stamp, constants, receipt missing, receipt mismatch, MIDI, chart, label, not strict, verdict refused) registered in tests/cli/CMakeLists.txt; tests/cli/factory_post.cmake bindings in the new shape
- [x] T005 [US1] accept.py `--out` and record options in scripts/experiments/review/accept.py (FR-003)
- [x] T006 [US1] `--out` case in scripts/experiments/review/tests/accept_test.py (both files, hashes, credit none, no replace)
- [x] T007 docs/cli/README.md: binding-check and the F29 credit step (FR-006)
- [x] T008 Build Release; run `^cli\.(factory_binding|factory_post|chart_accept)$`
