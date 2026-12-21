# MG-3438 core.mgl_schema_provider: the shipped MGL schema through the provider schema checker (asserted result and
# pinned tally; planted keywords refused). Qt-free; runs in every preset including core-only. Included from
# tests/CMakeLists.txt.
mg_test_program(mg_core_tests mgl_schema_provider_check core_standalone/mgl_schema_provider_check.cpp)
target_link_libraries(mgl_schema_provider_check PRIVATE mg_core)
mg_apply_flags(mgl_schema_provider_check)
add_test(NAME core.mgl_schema_provider COMMAND mg_core_tests mgl_schema_provider_check "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.mgl_schema_provider PROPERTIES PASS_REGULAR_EXPRESSION "mgl_schema_provider_check: OK" TIMEOUT 300)
