# test_ledger.py test_rejects_tampered_evidence: the recorded log hash does not match the file.
string(JSON doc SET "${doc}" features 1 checks 0 log_sha256 [["0000000000000000000000000000000000000000000000000000000000000000"]])
set(EXPECT "evidence hash mismatch")
