# Round 3 arrangement editing (MG-437..MG-441). Included from tests/CMakeLists.txt. Qt-free checks link only mg_core
# and run in every preset including core-only; the Qt panel tests live in tests/gui.

# MG-437: section move/duplicate/resize/split with note and harmony policy: per-item oracle, preview == commit, undo
# exact, every lock kind refused with the song unchanged, stale, meter and argument refusals, 10,000-note timing.
add_executable(section_edit_check core_standalone/section_edit_check.cpp)
target_link_libraries(section_edit_check PRIVATE mg_core)
mg_apply_flags(section_edit_check)
add_test(NAME core.section_edit COMMAND section_edit_check)
set_tests_properties(core.section_edit PROPERTIES PASS_REGULAR_EXPRESSION "section_edit_check: OK" TIMEOUT 300)


# MG-438: track management - identities, exact undo, confirmation-bound removal, locks, channel choice, group
# persistence (byte-identical songs without groups) and contrast-checked layer colours.
add_executable(track_ops_check core_standalone/track_ops_check.cpp)
target_link_libraries(track_ops_check PRIVATE mg_core)
mg_apply_flags(track_ops_check)
add_test(NAME core.track_ops COMMAND track_ops_check)
set_tests_properties(core.track_ops PROPERTIES PASS_REGULAR_EXPRESSION "track_ops_check: OK" TIMEOUT 300)
