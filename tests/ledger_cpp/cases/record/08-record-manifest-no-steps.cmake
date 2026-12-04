# US1-5: a manifest without `steps` (KeyError after source_revision was read; nothing saved).
include("${CMAKE_CURRENT_LIST_DIR}/../_mg838.cmake")
file(READ "${MG838_MANIFEST}" _m)
string(JSON _m REMOVE "${_m}" steps)
file(WRITE "${CASE_DIR}/manifest-no-steps.json" "${_m}")
set(CASE_ARGS record MG-836 "${CASE_DIR}/manifest-no-steps.json")
set(EXPECT_EMPTY_STDOUT ON)
set(EXPECT_UNCHANGED ON)
