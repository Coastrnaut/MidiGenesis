# test_ledger.py test_rejects_missing_evidence, changed by the owner 2026-12-05: .autonomy/evidence/ is local only
# (not in git), so a recorded log that is not available locally is counted in an info line, not an error.
string(JSON doc SET "${doc}" features 1 checks 0 log [[".autonomy/evidence/nope.log"]])
set(EXPECT "info: local evidence not available for")
set(EXPECT_EXIT 0)
