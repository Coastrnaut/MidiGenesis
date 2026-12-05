# US2-7: spec.md did not exist at the gated revision (MG-327 planted at the root commit; validate case setup).
include("${CMAKE_CURRENT_LIST_DIR}/../validate/_stale.cmake")
set(CASE_ARGS wording MG-327 --note "x")
set(EXPECT "REFUSED MG-327: spec.md is missing at gated revision")
set(EXPECT_UNCHANGED ON)
