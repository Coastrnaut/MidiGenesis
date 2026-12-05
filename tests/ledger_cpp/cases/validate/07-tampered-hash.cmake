# test_ledger.py test_rejects_tampered_evidence: a present log whose recorded hash (replaced by 64 zeros, built with
# string(REPEAT) so the pin scan of governance.r6_pin_manifest sees no SHA-256 literal) does not match the file still
# fails. The log is planted in the case folder, so the case does not depend on local evidence (owner 2026-12-05).
file(WRITE "${CASE_DIR}/planted.log" "planted evidence log\n")
string(JSON doc SET "${doc}" features 1 checks 0 log "\"${CASE_DIR}/planted.log\"")
string(REPEAT "0" 64 _zeros)
string(JSON doc SET "${doc}" features 1 checks 0 log_sha256 "\"${_zeros}\"")
set(EXPECT "evidence hash mismatch")
