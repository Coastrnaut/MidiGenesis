# MG-1156 (programme item F27): the REAPER sandbox receipt check. The planted self-test always runs; daw.sandbox_receipt
# validates the newest receipt under the operator's sandbox root (-DMG_DAW_SANDBOX_ROOT=<dir>) and is NOT RUN (exit 77, a
# CTest skip) without one. CTest never starts REAPER.
mg_add_repo_check(NAME daw.sandbox_receipt_planted CHECK daw-sandbox-receipt ARGS --self-test
    PASS_REGULAR_EXPRESSION "daw-sandbox-receipt self-test: OK")
set(MG_DAW_SANDBOX_ROOT "" CACHE PATH "REAPER sandbox root of cmake/owner/reaper_sandbox.cmake (MG-1156); empty = NOT RUN")
set(_mg_sandbox "${MG_DAW_SANDBOX_ROOT}")
if(_mg_sandbox STREQUAL "")
    set(_mg_sandbox "${CMAKE_BINARY_DIR}/no-reaper-sandbox")
endif()
mg_add_repo_check(NAME daw.sandbox_receipt CHECK daw-sandbox-receipt ARGS "${_mg_sandbox}" SKIP_RETURN_CODE 77)
