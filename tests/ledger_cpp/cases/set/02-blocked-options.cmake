# US2-1: pending -> blocked with every text option.
include("${CMAKE_CURRENT_LIST_DIR}/../_mg838.cmake")
mg838_plant_pending(868)
set(CASE_ARGS set MG-869 blocked --blocker "waits on the cutover feature" --next "resume after R6-264"
    --divergence "independent of MG-866" --note "lead decision (reversible): planted test note")
set(EXPECT "MG-869: pending -> blocked")
set(EXPECT_EXIT 0)
