# Quickstart: MG-2067

Build mg_core_tests, mg_qt_tests, midigenesis, midigenesis_ws and mg_repo_check, then:
`ctest --preset agent-ninja-release -R "^docs\.metric_scope_text$|metric"`

Expected: all passed. A red drift test: run `cmake/regen_generated.cmake` and compare; only the words of the scope may differ.
