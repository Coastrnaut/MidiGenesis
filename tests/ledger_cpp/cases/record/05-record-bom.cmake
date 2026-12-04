# US1-4: a manifest with a UTF-8 byte order mark (inside the repository: the scratch folder is in the build tree).
include("${CMAKE_CURRENT_LIST_DIR}/../_mg838.cmake")
mg838_plant_pending(868)
file(READ "${MG838_MANIFEST}" _m)
string(ASCII 239 187 191 _bom)
file(WRITE "${CASE_DIR}/manifest-bom.json" "${_bom}${_m}")
set(CASE_ARGS record MG-869 "${CASE_DIR}/manifest-bom.json")
set(EXPECT "recorded ")
set(EXPECT_EXIT 0)
