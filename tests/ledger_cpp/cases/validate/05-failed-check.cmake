# test_ledger.py test_rejects_failed_check: a check with exit_code 1.
string(JSON doc SET "${doc}" features 1 checks 0 exit_code 1)
set(EXPECT "exit_code 1")
