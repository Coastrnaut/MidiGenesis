# Round 3 AI composer workspace controls (MG-457..MG-461). Included from tests/CMakeLists.txt. Qt-free checks link only
# mg_core and run in every preset including core-only; the Qt panel tests live in tests/gui (globbed).

# MG-457: variant jobs (request before work, seeds, candidates, refusals, cumulative limits, interrupted jobs, reload).
add_executable(variant_jobs_check core_standalone/variant_jobs_check.cpp)
target_link_libraries(variant_jobs_check PRIVATE mg_core)
mg_apply_flags(variant_jobs_check)
add_test(NAME core.variant_jobs COMMAND variant_jobs_check)
set_tests_properties(core.variant_jobs PROPERTIES PASS_REGULAR_EXPRESSION "variant_jobs_check: OK" TIMEOUT 300)

# MG-458: run policy (permission statements, main refusal, milestones before the run, future-only changes, staging).
add_executable(run_policy_check core_standalone/run_policy_check.cpp)
target_link_libraries(run_policy_check PRIVATE mg_core)
mg_apply_flags(run_policy_check)
add_test(NAME core.run_policy COMMAND run_policy_check)
set_tests_properties(core.run_policy PROPERTIES PASS_REGULAR_EXPRESSION "run_policy_check: OK" TIMEOUT 300)

# MG-459: session controls (truthful state, start/pause/resume/cancel, save & close, reopen without dispatch, gate).
add_executable(session_controls_check core_standalone/session_controls_check.cpp)
target_link_libraries(session_controls_check PRIVATE mg_core)
mg_apply_flags(session_controls_check)
add_test(NAME core.session_controls COMMAND session_controls_check)
set_tests_properties(core.session_controls PROPERTIES PASS_REGULAR_EXPRESSION "session_controls_check: OK" TIMEOUT 300)

# MG-460: next action (derived from the task DAG with the readiness oracle; waiting reasons; honest counts; read-only).
add_executable(next_action_check core_standalone/next_action_check.cpp)
target_link_libraries(next_action_check PRIVATE mg_core)
mg_apply_flags(next_action_check)
add_test(NAME core.next_action COMMAND next_action_check)
set_tests_properties(core.next_action PROPERTIES PASS_REGULAR_EXPRESSION "next_action_check: OK" TIMEOUT 300)

# MG-461: provider handoff (classification, structured context preview, consent and budget rechecked, nothing sent).
add_executable(provider_handoff_check core_standalone/provider_handoff_check.cpp)
target_link_libraries(provider_handoff_check PRIVATE mg_core)
mg_apply_flags(provider_handoff_check)
add_test(NAME core.provider_handoff COMMAND provider_handoff_check)
set_tests_properties(core.provider_handoff PROPERTIES PASS_REGULAR_EXPRESSION "provider_handoff_check: OK" TIMEOUT 300)
