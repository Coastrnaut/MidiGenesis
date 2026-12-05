# Owner 2026-12-05: a present evidence log with a wrong hash still fails, also when the rest of the evidence is not
# available locally. All evidence paths move under a missing folder (as in a fresh clone), then MG-002's first check
# points at a planted log whose recorded hash is another file's.
string(REPLACE "\".autonomy/evidence/" "\".autonomy/no-such-evidence-dir/" doc "${doc}")
file(WRITE "${CASE_DIR}/present.log" "a present evidence log\n")
file(WRITE "${CASE_DIR}/other.log" "another log\n")
file(SHA256 "${CASE_DIR}/other.log" _other)
string(JSON doc SET "${doc}" features 1 checks 0 log "\"${CASE_DIR}/present.log\"")
string(JSON doc SET "${doc}" features 1 checks 0 log_sha256 "\"${_other}\"")
set(EXPECT "evidence hash mismatch for ${CASE_DIR}/present.log")
