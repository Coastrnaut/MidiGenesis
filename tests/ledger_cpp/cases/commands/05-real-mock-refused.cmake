# test_ledger.py test_rejects_real_validation_pass_with_mock through `real`: with no real evidence recorded, a pass on
# mock evidence is refused with the validator's message for the feature, nothing written.
include("${CMAKE_CURRENT_LIST_DIR}/../_mg870.cmake")
string(JSON doc SET "${doc}" features 62 real_validation evidence "[]")
set(CASE_ARGS real MG-063 pass --kind mock --evidence "${MG870_EVIDENCE}")
set(EXPECT "REFUSED MG-063: real_validation pass requires")
set(EXPECT_UNCHANGED ON)
