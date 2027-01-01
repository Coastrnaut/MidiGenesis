# AI song flow (MG-592, MG-593). Included from tests/CMakeLists.txt. Qt-free checks link only mg_core and run in
# every preset including core-only; the Qt flow test lives in tests/gui (globbed) and gets its timeout here.

# MG-593: LLM planning in song sessions (write-ahead request, one repair turn, refusal reasons, provenance, visible
# offline fallback, person-only adoption that starts the session's tasks; scripted mock providers only).
mg_test_program(mg_core_tests llm_song_plan_check core_standalone/llm_song_plan_check.cpp)
target_link_libraries(llm_song_plan_check PRIVATE mg_core)
mg_apply_flags(llm_song_plan_check)
add_test(NAME core.llm_song_plan COMMAND mg_core_tests llm_song_plan_check)
set_tests_properties(core.llm_song_plan PROPERTIES PASS_REGULAR_EXPRESSION "llm_song_plan_check: OK" TIMEOUT 300)

# MG-1128: the plan stage's bounded continuation, plan limit on every plan request and one failure code per stop
# (scripted mock providers only).
mg_test_program(mg_core_tests plan_continuation_check core_standalone/plan_continuation_check.cpp)
target_link_libraries(plan_continuation_check PRIVATE mg_core)
mg_apply_flags(plan_continuation_check)
add_test(NAME core.plan_continuation COMMAND mg_core_tests plan_continuation_check)
set_tests_properties(core.plan_continuation PROPERTIES PASS_REGULAR_EXPRESSION "plan_continuation_check: OK" TIMEOUT 300)

# MG-592: AI song creation flow, Qt-free part (step derived from the saved work; reviewed plan written back as MGL).
mg_test_program(mg_core_tests ai_song_flow_check core_standalone/ai_song_flow_check.cpp)
target_link_libraries(ai_song_flow_check PRIVATE mg_core)
mg_apply_flags(ai_song_flow_check)
add_test(NAME core.ai_song_flow COMMAND mg_core_tests ai_song_flow_check)
set_tests_properties(core.ai_song_flow PROPERTIES PASS_REGULAR_EXPRESSION "ai_song_flow_check: OK" TIMEOUT 300)
# MG-3986: an edited key or section name of a plan is used in full or refused; a renamed section keeps its details (Qt-free).
mg_test_program(mg_core_tests plan_edit_check core_standalone/plan_edit_check.cpp)
target_link_libraries(plan_edit_check PRIVATE mg_core)
mg_apply_flags(plan_edit_check)
# MG-4271: the report on brief and plan compares keys, not the words for them; stored reports keep their bytes (Qt-free).
mg_test_program(mg_core_tests mg4271_plan_report_keys_check core_standalone/mg4271_plan_report_keys_check.cpp)
target_link_libraries(mg4271_plan_report_keys_check PRIVATE mg_core)
mg_apply_flags(mg4271_plan_report_keys_check)
foreach(_mg4271 ac01 ac02 ac03)
    add_test(NAME backlog.mg_4271.${_mg4271} COMMAND mg_core_tests mg4271_plan_report_keys_check ${_mg4271})
    set_tests_properties(backlog.mg_4271.${_mg4271} PROPERTIES PASS_REGULAR_EXPRESSION "mg4271_plan_report_keys_check ${_mg4271}: OK" TIMEOUT 300)
endforeach()
foreach(_mg_edit key section)
    add_test(NAME ai.plan_edit_${_mg_edit} COMMAND mg_core_tests plan_edit_check ${_mg_edit})
    set_tests_properties(ai.plan_edit_${_mg_edit} PROPERTIES PASS_REGULAR_EXPRESSION "plan_edit_check: OK" TIMEOUT 300)
endforeach()

if(MIDIGENESIS_BUILD_QT AND TEST test_ai_song_flow)
    # The flow test opens on-disk song workspaces in temporary folders and runs the composer roles in a studio window.
    set_tests_properties(test_ai_song_flow PROPERTIES TIMEOUT 600)
    target_link_libraries(test_ai_song_flow PRIVATE Qt6::Sql)  # MG-4871: the test is another program that holds the song
endif()
# MG-1280: per-field plan value choices in the AI song flow (offscreen studio window on temporary song folders).
if(MIDIGENESIS_BUILD_QT AND TEST test_plan_value_choice)
    set_tests_properties(test_plan_value_choice PROPERTIES TIMEOUT 300)
endif()
# MG-621 owner amendment 2026-12-03 (second): chord_snap on for AI- and template-written leads (engine default off).
mg_test_program(mg_core_tests authored_leads_check core_standalone/authored_leads_check.cpp)
target_link_libraries(authored_leads_check PRIVATE mg_core)
mg_apply_flags(authored_leads_check)
add_test(NAME core.authored_leads COMMAND mg_core_tests authored_leads_check)
set_tests_properties(core.authored_leads PROPERTIES PASS_REGULAR_EXPRESSION "authored_leads_check: OK" TIMEOUT 300)

# Research mismatch item 11b (MG-593): a plan's TEMPO/METER differing from the brief is a stored, announced divergence;
# the brief's values stay unless the person adopts the plan's value (scripted mock providers only).
mg_test_program(mg_core_tests plan_divergence_check core_standalone/plan_divergence_check.cpp)
target_link_libraries(plan_divergence_check PRIVATE mg_core)
mg_apply_flags(plan_divergence_check)
add_test(NAME core.llm_song_plan_divergence COMMAND mg_core_tests plan_divergence_check)
set_tests_properties(core.llm_song_plan_divergence PROPERTIES PASS_REGULAR_EXPRESSION "plan_divergence_check: OK" TIMEOUT 300)

# MG-1141: truncated role answers are announced fallbacks with one reason code; every provenance of a step is an
# outcome with one `fallback` log event per fallback; no resend (scripted mock providers only).
mg_test_program(mg_core_tests role_fallback_check core_standalone/role_fallback_check.cpp)
target_link_libraries(role_fallback_check PRIVATE mg_mcp)
mg_apply_flags(role_fallback_check)
add_test(NAME core.role_fallback_outcomes COMMAND mg_core_tests role_fallback_check)
set_tests_properties(core.role_fallback_outcomes PROPERTIES PASS_REGULAR_EXPRESSION "role_fallback_check: OK" TIMEOUT 300)
# MG-2826: the role run summary (a cut bass role says "bass: truncated, fallback used"), the requested/optional work record and
# the paired output-limit comparison, on scripted mocks only.
mg_test_program(mg_core_tests role_run_report_check core_standalone/role_run_report_check.cpp)
target_link_libraries(role_run_report_check PRIVATE mg_core)
mg_apply_flags(role_run_report_check)
add_test(NAME core.role_run_report COMMAND mg_core_tests role_run_report_check)
set_tests_properties(core.role_run_report PROPERTIES PASS_REGULAR_EXPRESSION "role_run_report_check: OK" TIMEOUT 300)
# MG-1275: the matched-budget comparison plans a single-agent arm on the same partition, tools and limits (offline, synthetic).
mg_test_program(mg_core_tests matched_budget_arms_check core_standalone/matched_budget_arms_check.cpp)
target_link_libraries(matched_budget_arms_check PRIVATE mg_core)
mg_apply_flags(matched_budget_arms_check)
add_test(NAME core.matched_budget_arms COMMAND mg_core_tests matched_budget_arms_check)
set_tests_properties(core.matched_budget_arms PROPERTIES PASS_REGULAR_EXPRESSION "matched_budget_arms_check: OK")
# MG-1589: every one of the 20 role profiles can be chosen in the AI song flow and acts when chosen (offline, Qt-free).
mg_test_program(mg_core_tests all_roles_song_flow_check core_standalone/all_roles_song_flow_check.cpp)
target_link_libraries(all_roles_song_flow_check PRIVATE mg_core)
mg_apply_flags(all_roles_song_flow_check)
add_test(NAME backlog.cap_0214.ac02_all_20_roles_in_song_flow COMMAND mg_core_tests all_roles_song_flow_check)
set_tests_properties(backlog.cap_0214.ac02_all_20_roles_in_song_flow PROPERTIES PASS_REGULAR_EXPRESSION "all_roles_song_flow_check: OK" TIMEOUT 300)
# MG-1313: the saved settings of the roles hold in a run (offline, requests, length of an answer); stand-in AI only.
mg_test_program(mg_core_tests role_run_limits_check orchestration/role_run_limits_check.cpp)
target_link_libraries(role_run_limits_check PRIVATE mg_core)
mg_apply_flags(role_run_limits_check)
add_test(NAME orchestration.role_run_limits COMMAND mg_core_tests role_run_limits_check)
set_tests_properties(orchestration.role_run_limits PROPERTIES PASS_REGULAR_EXPRESSION "role_run_limits_check: OK" TIMEOUT 300)
if(MIDIGENESIS_BUILD_QT AND TEST test_ai_song_flow_roles)
    set_tests_properties(test_ai_song_flow_roles PROPERTIES TIMEOUT 300)
endif()

# MG-1978 (specs/1978-mg-1978-mgl-plan-and-diagnostics-system-persist): the plan's length against the brief's, announced
# and stored with the proposal; never a refusal reason (scripted mock providers only).
mg_test_program(mg_core_tests plan_duration_fit_check core_standalone/plan_duration_fit_check.cpp)
target_link_libraries(plan_duration_fit_check PRIVATE mg_core)
mg_apply_flags(plan_duration_fit_check)
add_test(NAME mgl.plan_duration_fit COMMAND mg_core_tests plan_duration_fit_check "${MG_FIXTURE_DIR}/mgl/mg1978")
set_tests_properties(mgl.plan_duration_fit PROPERTIES PASS_REGULAR_EXPRESSION "plan_duration_fit_check: OK" TIMEOUT 300)

# MG-3843: the generation specialists' provider requests carry their role label (mock providers only).
mg_test_program(mg_core_tests specialist_role_label_check core_standalone/specialist_role_label_check.cpp)
target_link_libraries(specialist_role_label_check PRIVATE mg_core)
mg_apply_flags(specialist_role_label_check)
add_test(NAME core.mg3843_specialist_role_label COMMAND mg_core_tests specialist_role_label_check)
set_tests_properties(core.mg3843_specialist_role_label PROPERTIES PASS_REGULAR_EXPRESSION "mg3843_specialist_role_label_check: OK" TIMEOUT 300)

# MG-1316 (CAP-0030): the person's retry of a rate-limited plan request sends the same request once, under a new attempt
# that names the failed one; nothing else is written; refusals record nothing.
mg_test_program(mg_core_tests plan_retry_check core_standalone/plan_retry_check.cpp)
target_link_libraries(plan_retry_check PRIVATE mg_core)
mg_apply_flags(plan_retry_check)
add_test(NAME backlog.cap_0030.ac01_retry_rate_limited_stage_only_reques COMMAND mg_core_tests plan_retry_check)
set_tests_properties(backlog.cap_0030.ac01_retry_rate_limited_stage_only_reques PROPERTIES PASS_REGULAR_EXPRESSION "plan_retry_check: OK"
    TIMEOUT 300)
