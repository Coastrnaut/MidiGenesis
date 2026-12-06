# MG-870 (ledger.py cmd_summary): a ledger cut before the cpptools amendment names the planned, not appended ids and
# the amendment command (the line itself depends on the plan: only its start is checked).
include("${CMAKE_CURRENT_LIST_DIR}/../_mg870.cmake")
mg870_pre_cpptools()
set(CASE_ARGS summary)
set(EXPECT "planned, not appended: MG-836..")
set(EXPECT_EXIT 0)
set(CASE_STDOUT_DROP "planned, not appended")
