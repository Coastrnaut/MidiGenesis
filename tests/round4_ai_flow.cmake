# Round 4 AI song flow - contextual AI actions and the AI activity view (MG-594, MG-595).
# Included from tests/CMakeLists.txt. Qt-free checks link only mg_core and run in every preset including core-only; the
# Qt tests live in tests/gui (globbed).

# MG-594: contextual AI actions - targets with locked tracks excluded, request validation, read-only previews equal to
# what is stored, candidates held in the approval inbox with the branch head unchanged, approval equals the preview,
# stale / agent / read-only / no-change / unavailable-provider refusals, mock provider seam (dispatch before call,
# refused and failed outcomes), replay as interrupted / uncertain.
add_executable(contextual_actions_check core_standalone/contextual_actions_check.cpp)
target_link_libraries(contextual_actions_check PRIVATE mg_core)
mg_apply_flags(contextual_actions_check)
add_test(NAME core.contextual_actions COMMAND contextual_actions_check)
set_tests_properties(core.contextual_actions PROPERTIES PASS_REGULAR_EXPRESSION "contextual_actions_check: OK" TIMEOUT 300)
