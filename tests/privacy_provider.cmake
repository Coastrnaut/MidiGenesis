# Privacy and provider group (Wave 1: MG-2299, MG-2574, MG-2620, MG-2623, MG-1325, MG-1330). Included from
# tests/CMakeLists.txt. Qt-free checks of the group; planted inputs, mocks and replays only - no provider is contacted.

# MG-2299 (R8-026, extends MG-062): local request status names unavailable, slow and cancelled.
mg_test_program(mg_core_tests local_request_status_check core_standalone/local_request_status_check.cpp)
target_link_libraries(local_request_status_check PRIVATE mg_core)
mg_apply_flags(local_request_status_check)
add_test(NAME backlog.r8_026.ac01 COMMAND mg_core_tests local_request_status_check)
set_tests_properties(backlog.r8_026.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "local_request_status_check: OK" TIMEOUT 300)

# MG-2574 (R8-301, extends MG-585): a declined consent prompt is an announced consent_declined fallback.
mg_test_program(mg_core_tests online_offer_consent_declined_check core_standalone/online_offer_consent_declined_check.cpp)
target_link_libraries(online_offer_consent_declined_check PRIVATE mg_core)
mg_apply_flags(online_offer_consent_declined_check)
add_test(NAME core.online_offer_consent_declined COMMAND mg_core_tests online_offer_consent_declined_check)
set_tests_properties(core.online_offer_consent_declined PROPERTIES PASS_REGULAR_EXPRESSION "online_offer_consent_declined_check: OK" TIMEOUT 300)

# MG-2620 (R8-347, extends MG-657): every audit record joins the sent effort with the served and requested model.
mg_test_program(mg_core_tests sent_effort_audit_check core_standalone/sent_effort_audit_check.cpp)
target_link_libraries(sent_effort_audit_check PRIVATE mg_core)
mg_apply_flags(sent_effort_audit_check)
add_test(NAME backlog.r8_347.ac01 COMMAND mg_core_tests sent_effort_audit_check)
set_tests_properties(backlog.r8_347.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "sent_effort_audit_check: OK" TIMEOUT 300)
