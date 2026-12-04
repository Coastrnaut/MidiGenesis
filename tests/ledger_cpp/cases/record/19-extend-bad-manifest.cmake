# US1-8: the provenance manifest's first record differs from the plan (renamed): refused, nothing written.
include("${CMAKE_CURRENT_LIST_DIR}/_cut.cmake")
file(READ "${REPO}/docs/lab/engineering/rounds/round6/ledger-append.json" _m)
string(JSON _m SET "${_m}" features 0 name [["planted name"]])
file(WRITE "${CASE_DIR}/bad-manifest.json" "${_m}")
set(CASE_ARGS extend --round 6 --manifest "${CASE_DIR}/bad-manifest.json")
set(EXPECT "MG-644 differs from manifest (name)")
set(EXPECT_UNCHANGED ON)
