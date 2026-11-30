# Round 3 layered piano roll (MG-407..MG-410). Included from tests/CMakeLists.txt. Qt-free checks link only mg_core
# and run in every preset including core-only; the Qt raster backend test lives in tests/gui.

# MG-407: scene, interval index (brute-force oracle), hit testing, draw list and recording backend.
add_executable(pianoroll_scene_check core_standalone/pianoroll_scene_check.cpp)
target_link_libraries(pianoroll_scene_check PRIVATE mg_core)
mg_apply_flags(pianoroll_scene_check)
add_test(NAME core.pianoroll_scene COMMAND pianoroll_scene_check)
set_tests_properties(core.pianoroll_scene PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_scene_check: OK" TIMEOUT 300)

# MG-408: exact integer viewport mapping and inverse, anchored zoom, variable-meter grid, bounds and long songs.
add_executable(pianoroll_viewport_check core_standalone/pianoroll_viewport_check.cpp)
target_link_libraries(pianoroll_viewport_check PRIVATE mg_core)
mg_apply_flags(pianoroll_viewport_check)
add_test(NAME core.pianoroll_viewport COMMAND pianoroll_viewport_check)
set_tests_properties(core.pianoroll_viewport PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_viewport_check: OK" TIMEOUT 300)

# MG-409: track layer model (visible/editable/active/order/colour keyed by stable track ID, independent of the song).
add_executable(pianoroll_layers_check core_standalone/pianoroll_layers_check.cpp)
target_link_libraries(pianoroll_layers_check PRIVATE mg_core)
mg_apply_flags(pianoroll_layers_check)
add_test(NAME core.pianoroll_layers COMMAND pianoroll_layers_check)
set_tests_properties(core.pianoroll_layers PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_layers_check: OK" TIMEOUT 300)
