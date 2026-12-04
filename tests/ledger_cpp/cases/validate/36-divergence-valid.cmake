# test_ledger.py test_divergence_note_allows_independent_work: MG-001 blocked, MG-002 passes with a divergence note.
string(JSON doc SET "${doc}" features 0 state [["blocked"]])
string(JSON doc SET "${doc}" features 0 blocker [["tool missing"]])
string(JSON doc SET "${doc}" features 1 divergence [["independent of MG-001 build output"]])
set(EXPECT "ledger valid")
set(EXPECT_EXIT 0)
