# MG-1038 (Round 8 F11-2): product SMF writer and reader against the independent oracle mg_oracle_smf (MG-1037).
# Included from tests/CMakeLists.txt (CMAKE_CURRENT_SOURCE_DIR is tests/). The product side is smf_contract_tool in
# mg_core_tests (mg_core only); the oracle stays a separate program; expectations are hand-written in expected/.
set(MG_SMF_CONTRACT "${CMAKE_CURRENT_SOURCE_DIR}/export/smf_contract")
mg_test_program(mg_core_tests smf_contract_tool "${MG_SMF_CONTRACT}/smf_contract_tool.cpp")
target_link_libraries(smf_contract_tool PRIVATE mg_core)
mg_apply_flags(smf_contract_tool)
add_test(NAME export.smf_contract COMMAND ${CMAKE_COMMAND}
    "-DTOOL=$<TARGET_FILE:mg_core_tests>" "-DSMF=$<TARGET_FILE:mg_oracle_smf>" "-DDIR=${MG_SMF_CONTRACT}"
    "-DFF=${CMAKE_CURRENT_SOURCE_DIR}/oracles/fileformat" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/export_smf_contract"
    -P "${MG_SMF_CONTRACT}/SmfExportContract.cmake")
# Judged by its exit code (the driver stops with FATAL_ERROR on any failure), so no test-honesty reason is needed.
set_tests_properties(export.smf_contract PROPERTIES TIMEOUT 300)
# MG-1039 (Round 8 F11-3): production MIDI pack timebase (odd meter, tempo change, common origin, one conductor,
# stems.json meter bars, checklist host note) against the independent oracle's --bars, --tuples and --dump.
add_test(NAME export.smf_pack_timebase COMMAND ${CMAKE_COMMAND}
    "-DTOOL=$<TARGET_FILE:mg_core_tests>" "-DSMF=$<TARGET_FILE:mg_oracle_smf>" "-DDIR=${MG_SMF_CONTRACT}"
    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/export_smf_pack_timebase" -P "${MG_SMF_CONTRACT}/SmfPackTimebase.cmake")
# Judged by its exit code (the driver stops with FATAL_ERROR on any failure), so no test-honesty reason is needed.
set_tests_properties(export.smf_pack_timebase PROPERTIES TIMEOUT 600)
# MG-1040 (Round 8 F11-4, R8F12-AC02): section clips of the production MIDI pack (crossing-note policy, sustain
# edges, timebase at the clip start, refusals, no byte change without clips) against the independent oracle.
add_test(NAME export.smf_pack_clips COMMAND ${CMAKE_COMMAND}
    "-DTOOL=$<TARGET_FILE:mg_core_tests>" "-DSMF=$<TARGET_FILE:mg_oracle_smf>" "-DDIR=${MG_SMF_CONTRACT}"
    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/export_smf_pack_clips" -P "${MG_SMF_CONTRACT}/SmfPackClips.cmake")
# Judged by its exit code (the driver stops with FATAL_ERROR on any failure), so no test-honesty reason is needed.
set_tests_properties(export.smf_pack_clips PROPERTIES TIMEOUT 600)
