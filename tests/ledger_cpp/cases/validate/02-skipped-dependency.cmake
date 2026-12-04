# test_ledger.py test_rejects_skipped_dependency: MG-002 passes while its predecessor MG-001 is pending.
string(JSON doc SET "${doc}" features 0 state [["pending"]])
set(EXPECT "MG-002: pass with predecessor MG-001 not passed (skipped dependency)")
