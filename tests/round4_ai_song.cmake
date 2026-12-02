# Round 4 AI song flow (MG-592, MG-593). Included from tests/CMakeLists.txt. Qt-free checks link only mg_core and run in
# every preset including core-only; the Qt flow test lives in tests/gui (globbed) and is marked serial here.

# MG-593: LLM planning in song sessions (write-ahead request, one repair turn, refusal reasons, provenance, visible
# offline fallback, person-only adoption that starts the session's tasks; scripted mock providers only).
add_executable(llm_song_plan_check core_standalone/llm_song_plan_check.cpp)
target_link_libraries(llm_song_plan_check PRIVATE mg_core)
mg_apply_flags(llm_song_plan_check)
add_test(NAME core.llm_song_plan COMMAND llm_song_plan_check)
set_tests_properties(core.llm_song_plan PROPERTIES PASS_REGULAR_EXPRESSION "llm_song_plan_check: OK" TIMEOUT 300)
