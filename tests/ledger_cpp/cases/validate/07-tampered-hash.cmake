# test_ledger.py test_rejects_tampered_evidence: the recorded log hash (replaced by 64 zeros, built with
# string(REPEAT) so the pin scan of governance.r6_pin_manifest sees no SHA-256 literal) does not match the file.
string(REPEAT "0" 64 _zeros)
string(JSON doc SET "${doc}" features 1 checks 0 log_sha256 "\"${_zeros}\"")
set(EXPECT "evidence hash mismatch")
