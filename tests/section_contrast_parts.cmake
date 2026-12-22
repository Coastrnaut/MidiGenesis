# MG-3040 core.section_contrast_parts: section contrast contributions listed apart (midigenesis/analysis/
# section_contrast_parts.h) on planted songs. Qt-free; runs in every preset including core-only. Included from
# tests/CMakeLists.txt.
mg_test_program(mg_core_tests section_contrast_parts_check core_standalone/section_contrast_parts_check.cpp)
target_link_libraries(section_contrast_parts_check PRIVATE mg_core)
mg_apply_flags(section_contrast_parts_check)
add_test(NAME core.section_contrast_parts COMMAND mg_core_tests section_contrast_parts_check)
set_tests_properties(core.section_contrast_parts PROPERTIES PASS_REGULAR_EXPRESSION "section_contrast_parts_check: OK" TIMEOUT 300)
