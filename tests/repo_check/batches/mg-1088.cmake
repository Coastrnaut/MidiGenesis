# MG-1088 (programme item F28): read-only metadata inventory of Ableton Live sets. The planted self-test always runs;
# daw.live_inventory reads the operator's folder of numbered sets (-DMG_LIVE_SETS=<dir>) and is NOT RUN (exit 77, a
# CTest skip) without one. It never opens Live, never writes inside the folder and reports any changed original.
mg_add_repo_check(NAME daw.live_inventory_selftest CHECK daw-live-inventory ARGS --self-test
    PASS_REGULAR_EXPRESSION "daw-live-inventory self-test: OK")
set(MG_LIVE_SETS "" CACHE PATH "folder of Ableton Live sets for the read-only inventory (MG-1088); empty = NOT RUN")
set(_mg_live "${MG_LIVE_SETS}")
if(_mg_live STREQUAL "")
    set(_mg_live "${CMAKE_BINARY_DIR}/no-live-sets")
endif()
mg_add_repo_check(NAME daw.live_inventory CHECK daw-live-inventory ARGS "${_mg_live}" SKIP_RETURN_CODE 77)
