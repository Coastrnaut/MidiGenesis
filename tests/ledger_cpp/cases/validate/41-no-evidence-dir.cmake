# Owner 2026-12-05: .autonomy/evidence/ is local only (not in git); a fresh clone or CI has no evidence folder. Every
# recorded log and manifest path is moved under a folder that does not exist, as in such a checkout: the ledger is
# still valid and validate names the absent references in an info line.
string(REPLACE "\".autonomy/evidence/" "\".autonomy/no-such-evidence-dir/" doc "${doc}")
if(EXISTS "${REPO}/.autonomy/no-such-evidence-dir")
    message(FATAL_ERROR "41-no-evidence-dir: ${REPO}/.autonomy/no-such-evidence-dir must not exist")
endif()
set(EXPECT "info: local evidence not available for")
set(EXPECT_EXIT 0)
