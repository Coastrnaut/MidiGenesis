# test_ledger.py test_rejects_missing_evidence: the check's log does not exist.
string(JSON doc SET "${doc}" features 1 checks 0 log [[".autonomy/evidence/nope.log"]])
set(EXPECT "MG-002: missing evidence log .autonomy/evidence/nope.log")
