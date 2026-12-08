# MG-915: mg_evidence_poll, the E15 endpoint poller. A separate program because mg_evidence stays network-free
# (governance.r7_evidence_no_qt): it reads the connection tables through the offline probe's platform layer
# (mg_offline_os, tools/repo_check) and links mg_core only for JSON and the platform helpers.
add_executable(mg_evidence_poll poll_main.cpp)
target_link_libraries(mg_evidence_poll PRIVATE mg_offline_os mg_core)
mg_apply_flags(mg_evidence_poll)
