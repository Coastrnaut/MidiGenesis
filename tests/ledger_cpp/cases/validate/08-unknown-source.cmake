# test_ledger.py test_rejects_stale_or_unknown_source: MG-137's source revision does not exist.
string(JSON doc SET "${doc}" features 136 source_revision [["1234567890abcdef1234567890abcdef12345678"]])
set(EXPECT "MG-137: source_revision 1234567890abcdef1234567890abcdef12345678 does not exist")
