# MG-915: mg_evidence_poll, the E15 endpoint poller. A separate program because mg_evidence stays network-free
# (governance.r7_evidence_no_qt): it reads the connection tables through the offline probe's platform layer
# (mg_offline_os, tools/repo_check) and links mg_core only for JSON and the platform helpers.
add_executable(mg_evidence_poll poll_main.cpp)
target_link_libraries(mg_evidence_poll PRIVATE mg_offline_os mg_core)
mg_apply_flags(mg_evidence_poll)
# mg_evidence starts its children through mg_evidence_poll exec from its own folder (tools/evidence/proc.cpp, run.cpp,
# op_child.cpp), so the poller goes where mg_evidence goes. The full Windows build has one shared folder from
# qt_standard_project_setup(); builds without it (the Qt-free core build) put mg_evidence beside
# midigenesis_studio_core (tools/evidence/CMakeLists.txt) and the poller with it (gate GE core failures: E13, E26, E39
# and the runner stand-ins ended analysis_error: FileNotFoundError, "mg_evidence_poll.exe is not recognized").
if(NOT CMAKE_RUNTIME_OUTPUT_DIRECTORY AND TARGET midigenesis_studio_core)
    get_target_property(_mg_studio_core_dir midigenesis_studio_core BINARY_DIR)
    set_target_properties(mg_evidence_poll PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${_mg_studio_core_dir}")
endif()
