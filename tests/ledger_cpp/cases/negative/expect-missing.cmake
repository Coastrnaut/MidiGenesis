# Negative case for governance.r6_ledger_cpp_negative: the unmodified ledger with an expected message that ledger.py
# never prints, so a correct harness must reject the case as not effective although both tools agree.
set(EXPECT "MG-000: this message does not exist")
set(EXPECT_EXIT 0)
