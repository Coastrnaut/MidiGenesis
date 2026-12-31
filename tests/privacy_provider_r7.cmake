# R7-G006 (privacy and provider, local models). Included by tests/CMakeLists.txt, so CMAKE_CURRENT_SOURCE_DIR is tests/.
# Qt-free checks link only mg_core and run in every preset; the Qt tests are inside the Qt guard below.

# MG-2355 (extends MG-178) backlog.r8_082.ac01: the privacy notice states recipient, retention and who controls what the
# recipient keeps (statement retention_control), for every recipient kind.
mg_test_program(mg_core_tests mg2355_retention_role_check ai/privacy/mg2355_retention_role_check.cpp)
target_link_libraries(mg2355_retention_role_check PRIVATE mg_core)
mg_apply_flags(mg2355_retention_role_check)
add_test(NAME backlog.r8_082.ac01 COMMAND mg_core_tests mg2355_retention_role_check)
set_tests_properties(backlog.r8_082.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "mg2355_retention_role_check: OK" TIMEOUT 300)

# MG-2579 (extends MG-589) backlog.r8_306.ac01/ac02: the routed run record names the server that received the brief beside the
# requested instance id (instance) and keeps the model id the answer returned as reported (returned).
mg_test_program(mg_core_tests mg2579_run_record_check ai/privacy/mg2579_run_record_check.cpp)
target_link_libraries(mg2579_run_record_check PRIVATE mg_core)
mg_apply_flags(mg2579_run_record_check)
add_test(NAME backlog.r8_306.ac01 COMMAND mg_core_tests mg2579_run_record_check instance)
set_tests_properties(backlog.r8_306.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "mg2579_run_record_check instance: OK" TIMEOUT 300)
add_test(NAME backlog.r8_306.ac02 COMMAND mg_core_tests mg2579_run_record_check returned)
set_tests_properties(backlog.r8_306.ac02 PROPERTIES PASS_REGULAR_EXPRESSION "mg2579_run_record_check returned: OK" TIMEOUT 300)

# MG-1369 (CAP-0083) backlog.cap_0083.ac01: a request waits as long as the provider's rate-limit headers say; a 429 stops after one send.
mg_test_program(mg_core_tests mg1369_header_pace_check ai/budget/mg1369_header_pace_check.cpp)
target_link_libraries(mg1369_header_pace_check PRIVATE mg_core)
mg_apply_flags(mg1369_header_pace_check)
add_test(NAME backlog.cap_0083.ac01_pace_provider_call_rate_limit_header COMMAND mg_core_tests mg1369_header_pace_check)
set_tests_properties(backlog.cap_0083.ac01_pace_provider_call_rate_limit_header PROPERTIES
    PASS_REGULAR_EXPRESSION "mg1369_header_pace_check: OK" FAIL_REGULAR_EXPRESSION "mg1369_header_pace_check: FAIL" TIMEOUT 300)

# MG-2922 (new capability under MG-1141) backlog.mg2922.ac01: the recovery view lists skipped optional roles even when complete,
# one damaged part, the later roles never attempted and the roles to run again. Synthetic outcomes only (not evidence).
mg_test_program(mg_core_tests mg2922_role_recovery_check core_standalone/mg2922_role_recovery_check.cpp)
target_link_libraries(mg2922_role_recovery_check PRIVATE mg_core)
mg_apply_flags(mg2922_role_recovery_check)
add_test(NAME backlog.mg2922.ac01 COMMAND mg_core_tests mg2922_role_recovery_check)
set_tests_properties(backlog.mg2922.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "mg2922_role_recovery_check: OK" TIMEOUT 300)

# MG-2421 (extends MG-288) backlog.r8_148.ac01: the declarations behind the MG-288 intentional exceptions survive a song.mid
# round trip with song marks, so the exception verdicts are unchanged; dropping them is caught.
mg_test_program(mg_core_tests mg2421_declared_exception_roundtrip_check core_standalone/mg2421_declared_exception_roundtrip_check.cpp)
target_link_libraries(mg2421_declared_exception_roundtrip_check PRIVATE mg_core)
mg_apply_flags(mg2421_declared_exception_roundtrip_check)
add_test(NAME backlog.r8_148.ac01 COMMAND mg_core_tests mg2421_declared_exception_roundtrip_check)
set_tests_properties(backlog.r8_148.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "mg2421_declared_exception_roundtrip_check: OK" TIMEOUT 300)

# MG-2302 (extends MG-071) backlog.r8_029.ac01: the phrase outcome record says mock, model or fallback; only a model's notes
# count as model validation; a mock result is marked "mock result: not model validation". Scripted providers only.
mg_test_program(mg_core_tests mg2302_mock_phrase_record_check ai/privacy/mg2302_mock_phrase_record_check.cpp)
target_link_libraries(mg2302_mock_phrase_record_check PRIVATE mg_core)
mg_apply_flags(mg2302_mock_phrase_record_check)
add_test(NAME backlog.r8_029.ac01 COMMAND mg_core_tests mg2302_mock_phrase_record_check)
set_tests_properties(backlog.r8_029.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "mg2302_mock_phrase_record_check: OK" TIMEOUT 300)

# MG-2443 (extends MG-331) backlog.r8_170.ac01: an assistant merge or promotion through the MCP song tools, then a reopen,
# leaves the person's recorded song consent unchanged (grants, anchor, store bytes); no consent tool. Links mg_mcp.
mg_test_program(mg_core_tests mg2443_consent_merge_check mcp/mg2443_consent_merge_check.cpp)
target_link_libraries(mg2443_consent_merge_check PRIVATE mg_mcp)
mg_apply_flags(mg2443_consent_merge_check)
add_test(NAME backlog.r8_170.ac01 COMMAND mg_core_tests mg2443_consent_merge_check)
set_tests_properties(backlog.r8_170.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "mg2443_consent_merge_check: OK" TIMEOUT 300)

# MG-2300 (extends MG-062) backlog.r8_027.ac01: the Play status names the sound source and the FluidSynth fallback cause.
if(MIDIGENESIS_BUILD_QT AND TARGET mg_gui)
    mg_test_program(mg_studio_tests mg2300_play_fallback_reason "${CMAKE_CURRENT_SOURCE_DIR}/gui/mg2300_play_fallback_reason_test.cpp")
    target_link_libraries(mg2300_play_fallback_reason PRIVATE mg_core mg_gui Qt6::Test Qt6::Core Qt6::Widgets)
    set_target_properties(mg2300_play_fallback_reason PROPERTIES AUTOMOC ON)
    mg_apply_flags(mg2300_play_fallback_reason)
    add_test(NAME backlog.r8_027.ac01 COMMAND mg_studio_tests mg2300_play_fallback_reason)
    set_tests_properties(backlog.r8_027.ac01 PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")

    # MG-1310 (CAP-0024 AC-1): after "Delete words" and a close, the deleted request's words are only in the song's stored
    # drafts (byte scan of the database and its write-ahead log); a planted UI-only delete must be caught.
    mg_test_program(mg_studio_tests mg1310_erase_bytes "${CMAKE_CURRENT_SOURCE_DIR}/gui/mg1310_erase_bytes_test.cpp")
    target_link_libraries(mg1310_erase_bytes PRIVATE mg_core mg_gui Qt6::Test Qt6::Core Qt6::Widgets Qt6::Sql)
    set_target_properties(mg1310_erase_bytes PROPERTIES AUTOMOC ON)
    mg_apply_flags(mg1310_erase_bytes)
    add_test(NAME backlog.cap_0024.ac01_erased_words_absent_db_wal COMMAND mg_studio_tests mg1310_erase_bytes)
    set_tests_properties(backlog.cap_0024.ac01_erased_words_absent_db_wal PROPERTIES PASS_REGULAR_EXPRESSION "mg1310_erase_bytes: OK" TIMEOUT 300
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")

    # MG-2562 (extends MG-545) backlog.r8_289.ac01: panning a dense chord passage (real wheel events, real paint path) stays
    # within the 100 ms budget at p95; writes mg2562_pan_dense_chord.json into the working folder. RUN_SERIAL: it times.
    mg_test_program(mg_studio_tests mg2562_pan_dense_chord "${CMAKE_CURRENT_SOURCE_DIR}/gui/mg2562_pan_dense_chord_test.cpp")
    target_link_libraries(mg2562_pan_dense_chord PRIVATE mg_core mg_gui Qt6::Test Qt6::Core Qt6::Widgets)
    set_target_properties(mg2562_pan_dense_chord PROPERTIES AUTOMOC ON)
    mg_apply_flags(mg2562_pan_dense_chord)
    add_test(NAME backlog.r8_289.ac01 COMMAND mg_studio_tests mg2562_pan_dense_chord)
    set_tests_properties(backlog.r8_289.ac01 PROPERTIES TIMEOUT 300 RUN_SERIAL TRUE ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")

    # MG-2798 (extends MG-117) backlog.r8_525.ac01: the Models dock shows no licence-blocked local Qwen entry; the local
    # OpenAI-compatible provider choice is enabled; no network object; both planted faults caught. Temporary settings only.
    mg_test_program(mg_studio_tests mg2798_models_dock_state "${CMAKE_CURRENT_SOURCE_DIR}/gui/mg2798_models_dock_state_test.cpp")
    target_link_libraries(mg2798_models_dock_state PRIVATE mg_core mg_gui Qt6::Test Qt6::Core Qt6::Widgets)
    set_target_properties(mg2798_models_dock_state PROPERTIES AUTOMOC ON)
    mg_apply_flags(mg2798_models_dock_state)
    add_test(NAME backlog.r8_525.ac01 COMMAND mg_studio_tests mg2798_models_dock_state)
    set_tests_properties(backlog.r8_525.ac01 PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()

# MG-2367 (extends MG-198) backlog.r8_094.ac01: `--print-config` ends with the four-step connection readiness section; install
# step "action needed" for a build-tree executable, handshake never marked ready; both planted faults caught. Links mg_mcp.
mg_test_program(mg_core_tests mg2367_readiness_check mcp/mg2367_readiness_check.cpp)
target_link_libraries(mg2367_readiness_check PRIVATE mg_mcp)
mg_apply_flags(mg2367_readiness_check)
add_test(NAME backlog.r8_094.ac01 COMMAND mg_core_tests mg2367_readiness_check)
set_tests_properties(backlog.r8_094.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "mg2367_readiness_check: OK" TIMEOUT 300)

# MG-2984 (new capability provider-privacy: attempt.failure-class) backlog.mg2984.ac01: each provider response is classified
# with the served model as reported, the runtime and the visible byte count. Synthetic responses only (not evidence).
mg_test_program(mg_core_tests mg2984_attempt_class_check ai/privacy/mg2984_attempt_class_check.cpp)
target_link_libraries(mg2984_attempt_class_check PRIVATE mg_core)
mg_apply_flags(mg2984_attempt_class_check)
add_test(NAME backlog.mg2984.ac01 COMMAND mg_core_tests mg2984_attempt_class_check)
set_tests_properties(backlog.mg2984.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "mg2984_attempt_class_check: OK" TIMEOUT 300)

# MG-2983 (new capability provider-privacy: run-record) backlog.mg2983.ac01/ac02: the provider run record shows the effective
# route, source and settings per role and announces each offline fallback (route); repair turns carry the previous rejection's
# reason, path and message and the four outcomes are counted apart (repair). Synthetic fixtures, loopback profiles, no key.
mg_test_program(mg_core_tests mg2983_provider_run_record_check core_standalone/mg2983_provider_run_record_check.cpp)
target_link_libraries(mg2983_provider_run_record_check PRIVATE mg_core)
mg_apply_flags(mg2983_provider_run_record_check)
add_test(NAME backlog.mg2983.ac01 COMMAND mg_core_tests mg2983_provider_run_record_check route)
set_tests_properties(backlog.mg2983.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "mg2983_provider_run_record_check route: OK" TIMEOUT 300)
add_test(NAME backlog.mg2983.ac02 COMMAND mg_core_tests mg2983_provider_run_record_check repair)
set_tests_properties(backlog.mg2983.ac02 PROPERTIES PASS_REGULAR_EXPRESSION "mg2983_provider_run_record_check repair: OK" TIMEOUT 300)

# MG-2519 (R8-246, extends MG-462) backlog.r8_246.ac01..ac03: a budget stop finishes the song offline (announced); a stopped
# run is offered an offline finish and only the explicit choice makes one; remote and offline songs are compared with no
# equivalence claim. Synthetic inputs, no provider. The mock production run is backlog.r8_246.ac02_run (tests/qt).
mg_test_program(mg_core_tests mg2519_stop_finish_check core_standalone/mg2519_stop_finish_check.cpp)
target_link_libraries(mg2519_stop_finish_check PRIVATE mg_core)
mg_apply_flags(mg2519_stop_finish_check)
add_test(NAME backlog.r8_246.ac01 COMMAND mg_core_tests mg2519_stop_finish_check budget)
set_tests_properties(backlog.r8_246.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "mg2519_stop_finish_check budget: OK" TIMEOUT 300)
add_test(NAME backlog.r8_246.ac02 COMMAND mg_core_tests mg2519_stop_finish_check stopped)
set_tests_properties(backlog.r8_246.ac02 PROPERTIES PASS_REGULAR_EXPRESSION "mg2519_stop_finish_check stopped: OK" TIMEOUT 300)
add_test(NAME backlog.r8_246.ac03 COMMAND mg_core_tests mg2519_stop_finish_check compare)
set_tests_properties(backlog.r8_246.ac03 PROPERTIES PASS_REGULAR_EXPRESSION "mg2519_stop_finish_check compare: OK" TIMEOUT 300)

# MG-2576 (extends MG-587): one-step Claude connect residual decisions (retired saved model on reopen; one connect flow).
mg_test_program(mg_core_tests mg2576_connect_reopen_check core_standalone/mg2576_connect_reopen_check.cpp)
target_link_libraries(mg2576_connect_reopen_check PRIVATE mg_core)
mg_apply_flags(mg2576_connect_reopen_check)
add_test(NAME backlog.r8_303.ac01 COMMAND mg_core_tests mg2576_connect_reopen_check reopen)
set_tests_properties(backlog.r8_303.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "mg2576_connect_reopen_check reopen: OK" TIMEOUT 300)
add_test(NAME backlog.r8_303.ac02 COMMAND mg_core_tests mg2576_connect_reopen_check flow)
set_tests_properties(backlog.r8_303.ac02 PROPERTIES PASS_REGULAR_EXPRESSION "mg2576_connect_reopen_check flow: OK" TIMEOUT 300)

# MG-2871 (capability MG-1141): truncation diagnosis and delivery outcomes per role (synthetic facts, nothing sent).
mg_test_program(mg_core_tests mg2871_truncation_diagnosis_check core_standalone/mg2871_truncation_diagnosis_check.cpp)
target_link_libraries(mg2871_truncation_diagnosis_check PRIVATE mg_core)
mg_apply_flags(mg2871_truncation_diagnosis_check)
foreach(_mg2871 IN ITEMS "ac01|reply" "ac02|batch" "ac03|stages")
    string(REPLACE "|" ";" _mg2871 "${_mg2871}")
    list(GET _mg2871 0 _name)
    list(GET _mg2871 1 _mode)
    add_test(NAME backlog.mg2871.${_name} COMMAND mg_core_tests mg2871_truncation_diagnosis_check ${_mode})
    set_tests_properties(backlog.mg2871.${_name} PROPERTIES PASS_REGULAR_EXPRESSION "mg2871_truncation_diagnosis_check ${_mode}: OK" TIMEOUT 300)
endforeach()

# MG-4907 AC-1: MG-2871's diagnosis on planted run folders, new and older records (nothing sent).
mg_test_program(mg_core_tests reply_records_check core_standalone/reply_records_check.cpp)
target_link_libraries(reply_records_check PRIVATE mg_core)
mg_apply_flags(reply_records_check)
add_test(NAME backlog.mg4907.ac01 COMMAND mg_core_tests reply_records_check)
set_tests_properties(backlog.mg4907.ac01 PROPERTIES TIMEOUT 120)

# MG-2531 (extends MG-487) backlog.mg2531.ac01: the excluded-bar listing of a scoped payload (outside the selection, private
# tracks, private regions), its text line and its cross-check against the context; two planted listings are rejected.
mg_test_program(mg_core_tests mg2531_excluded_bars_check ai/privacy/mg2531_excluded_bars_check.cpp)
target_link_libraries(mg2531_excluded_bars_check PRIVATE mg_core)
mg_apply_flags(mg2531_excluded_bars_check)
add_test(NAME backlog.mg2531.ac01 COMMAND mg_core_tests mg2531_excluded_bars_check)
set_tests_properties(backlog.mg2531.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "mg2531_excluded_bars_check: OK" TIMEOUT 300)

# MG-2356 (extends MG-179) backlog.mg2356.ac01..ac03: the privacy notice is tied to the current inputs (staleness by line
# id), states the rights condition for imported material and names every sent part of the musical summary; each mode
# rejects one planted fault.
mg_test_program(mg_core_tests mg2356_notice_check ai/privacy/mg2356_notice_check.cpp)
target_link_libraries(mg2356_notice_check PRIVATE mg_core)
mg_apply_flags(mg2356_notice_check)
add_test(NAME backlog.mg2356.ac01 COMMAND mg_core_tests mg2356_notice_check ac01)
set_tests_properties(backlog.mg2356.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "mg2356_notice_check ac01: OK" TIMEOUT 300)
add_test(NAME backlog.mg2356.ac02 COMMAND mg_core_tests mg2356_notice_check ac02)
set_tests_properties(backlog.mg2356.ac02 PROPERTIES PASS_REGULAR_EXPRESSION "mg2356_notice_check ac02: OK" TIMEOUT 300)
add_test(NAME backlog.mg2356.ac03 COMMAND mg_core_tests mg2356_notice_check ac03)
set_tests_properties(backlog.mg2356.ac03 PROPERTIES PASS_REGULAR_EXPRESSION "mg2356_notice_check ac03: OK" TIMEOUT 300)

# MG-2596 (extends MG-625) backlog.r8_323.ac01: the session audit record says whether the local runtime followed the
# reasoning setting it was handed (effort_accepted), from the reply's own report; a planted reverted record is caught.
mg_test_program(mg_core_tests r8_323_reasoning_verdict_check ai/audit/r8_323_reasoning_verdict_check.cpp)
target_link_libraries(r8_323_reasoning_verdict_check PRIVATE mg_core)
mg_apply_flags(r8_323_reasoning_verdict_check)
add_test(NAME backlog.r8_323.ac01 COMMAND mg_core_tests r8_323_reasoning_verdict_check)
set_tests_properties(backlog.r8_323.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "r8_323_reasoning_verdict_check: OK" TIMEOUT 300)

# MG-2511 (extends MG-449) backlog.r8_238.ac01: a template screening hit on legitimate multilingual wording (Persian,
# Hindi, Hebrew) is explained with the character, its position, the writing systems that use it and a fix; the refusals
# are unchanged and a planted generic-only explanation is caught.
mg_test_program(mg_core_tests r8_238_screening_explanation_check core_standalone/r8_238_screening_explanation_check.cpp)
target_link_libraries(r8_238_screening_explanation_check PRIVATE mg_core)
mg_apply_flags(r8_238_screening_explanation_check)
add_test(NAME backlog.r8_238.ac01 COMMAND mg_core_tests r8_238_screening_explanation_check)
set_tests_properties(backlog.r8_238.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "r8_238_screening_explanation_check: OK" TIMEOUT 300)

# MG-2515 (extends MG-455) backlog.r8_242.ac01/ac02: the revision send preview names a changed role model before
# sending, and one announcement line is given per role whose configured model differs from its latest proposal; a
# planted preview and a planted announcement without the change are caught.
mg_test_program(mg_core_tests r8_242_role_model_change_check core_standalone/r8_242_role_model_change_check.cpp)
target_link_libraries(r8_242_role_model_change_check PRIVATE mg_core)
mg_apply_flags(r8_242_role_model_change_check)
add_test(NAME backlog.r8_242.ac01 COMMAND mg_core_tests r8_242_role_model_change_check ac01)
set_tests_properties(backlog.r8_242.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "r8_242_role_model_change_check ac01: OK" TIMEOUT 300)
add_test(NAME backlog.r8_242.ac02 COMMAND mg_core_tests r8_242_role_model_change_check ac02)
set_tests_properties(backlog.r8_242.ac02 PROPERTIES PASS_REGULAR_EXPRESSION "r8_242_role_model_change_check ac02: OK" TIMEOUT 300)

# MG-4314: a text for an AI goes out whole or the request is refused before the send, with nothing booked. Scripted answers
# only. The chains, the send report and the studio's messages: test_mg4314_never_cut* in tests/qt/CMakeLists.txt.
mg_test_program(mg_core_tests never_cut_check ai/privacy/never_cut_check.cpp)
target_link_libraries(never_cut_check PRIVATE mg_core)
mg_apply_flags(never_cut_check)
foreach(_never_cut IN ITEMS whole refused verbs budgets later records)
    add_test(NAME core.never_cut.${_never_cut} COMMAND mg_core_tests never_cut_check ${_never_cut})
    set_tests_properties(core.never_cut.${_never_cut} PROPERTIES PASS_REGULAR_EXPRESSION "never_cut_check ${_never_cut}: OK" TIMEOUT 300)
endforeach()

# MG-1368 (CAP-0082): prompt caching marks the stable song-context turn, never the turns a tool conversation adds (ac01,
# Qt body test), and each Claude call made with caching on records what was marked (ac01_record, Qt-free). Scripted
# providers only; nothing is sent.
mg_test_program(mg_core_tests mg1368_cache_record_check ai/privacy/mg1368_cache_record_check.cpp)
target_link_libraries(mg1368_cache_record_check PRIVATE mg_core)
mg_apply_flags(mg1368_cache_record_check)
add_test(NAME backlog.cap_0082.ac01_record COMMAND mg_core_tests mg1368_cache_record_check)
set_tests_properties(backlog.cap_0082.ac01_record PROPERTIES PASS_REGULAR_EXPRESSION "mg1368_cache_record_check: OK" TIMEOUT 300)
if(MIDIGENESIS_BUILD_QT)
    add_test(NAME backlog.cap_0082.ac01_mark_stable_song_context_prompt_cach COMMAND mg_qt_tests test_mg1368_stable_context_body)
    set_tests_properties(backlog.cap_0082.ac01_mark_stable_song_context_prompt_cach PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()

# MG-1371 (CAP-0085) ac01: a budget notice, when a caller sets one, states the calls and output tokens left on each
# follow-up request of a tool conversation and counts down; unset, requests are unchanged. Scripted providers only.
mg_test_program(mg_core_tests mg1371_budget_notice_check core_standalone/mg1371_budget_notice_check.cpp)
target_link_libraries(mg1371_budget_notice_check PRIVATE mg_core)
mg_apply_flags(mg1371_budget_notice_check)
add_test(NAME backlog.cap_0085.ac01_tell_model_remaining_budget_turn COMMAND mg_core_tests mg1371_budget_notice_check)
set_tests_properties(backlog.cap_0085.ac01_tell_model_remaining_budget_turn PROPERTIES PASS_REGULAR_EXPRESSION "mg1371_budget_notice_check: OK" TIMEOUT 300)

# MG-1367 AC-2 (CAP-0081): no timing or allowance words in the requests of the plan, long plan and sentence brief paths
# (whole words elapsed, remaining, allowance); a planted builder is caught at its place.
mg_test_program(mg_core_tests mg1367_timing_terms_check "${CMAKE_CURRENT_SOURCE_DIR}/ai/privacy/mg1367_timing_terms_check.cpp")
target_link_libraries(mg1367_timing_terms_check PRIVATE mg_core)
mg_apply_flags(mg1367_timing_terms_check)
add_test(NAME backlog.cap_0081.ac02_keep_timing_allowance_out_request COMMAND mg_core_tests mg1367_timing_terms_check)
set_tests_properties(backlog.cap_0081.ac02_keep_timing_allowance_out_request PROPERTIES PASS_REGULAR_EXPRESSION "mg1367_timing_terms_check: OK"
    TIMEOUT 300)

# MG-1367 AC-2: the tools that the roles offer to a model hold none of the three words either. Links mg_mcp.
mg_test_program(mg_core_tests mg1367_role_tools_timing_check ai/privacy/mg1367_role_tools_timing_check.cpp)
target_link_libraries(mg1367_role_tools_timing_check PRIVATE mg_mcp)
mg_apply_flags(mg1367_role_tools_timing_check)
add_test(NAME core.mg1367_role_tools_timing COMMAND mg_core_tests mg1367_role_tools_timing_check)
set_tests_properties(core.mg1367_role_tools_timing PROPERTIES PASS_REGULAR_EXPRESSION "mg1367_role_tools_timing_check: OK" TIMEOUT 300)
