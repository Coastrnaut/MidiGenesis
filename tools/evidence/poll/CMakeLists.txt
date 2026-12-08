# MG-915: mg_evidence_poll, the E15 endpoint poller. A separate program because mg_evidence stays network-free
# (governance.r7_evidence_no_qt): it reads the connection tables through the offline probe's platform layer
# (mg_offline_os, tools/repo_check) and links mg_core only for JSON and the platform helpers.
add_executable(mg_evidence_poll poll_main.cpp)
target_link_libraries(mg_evidence_poll PRIVATE mg_offline_os mg_core)
mg_apply_flags(mg_evidence_poll)
# MAC-TEST-046: mg_evidence's children start through mg_evidence_poll exec, found beside the calling program
# (programDir(), the studio core's folder for the runner's dry runs). Builds without a shared output folder (the
# Qt-free core build) left the poller in tools/evidence/poll, so E13, E26 and the runner stand-ins failed there with
# "mg_evidence_poll: No such file or directory". It goes beside midigenesis_studio_core, as mg_evidence does
# (tools/evidence/CMakeLists.txt); the full build's shared folder is unchanged.
if(NOT CMAKE_RUNTIME_OUTPUT_DIRECTORY AND TARGET midigenesis_studio_core)
    get_target_property(_mg_studio_core_dir midigenesis_studio_core BINARY_DIR)
    set_target_properties(mg_evidence_poll PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${_mg_studio_core_dir}")
endif()
