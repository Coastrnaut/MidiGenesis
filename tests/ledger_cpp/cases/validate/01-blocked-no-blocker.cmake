# test_ledger.py test_rejects_blocked_without_blocker: MG-004 blocked without blocker text.
string(JSON doc SET "${doc}" features 3 state [["blocked"]])
string(JSON doc SET "${doc}" features 3 blocker null)
set(EXPECT "MG-004: blocked requires blocker text")
