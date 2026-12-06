# test_round2_audit.py test_05_stale_spec: spec/plan changed after the gated revision, no wording note.
include("${CMAKE_CURRENT_LIST_DIR}/_stale.cmake")
set(EXPECT "a wording-only change needs `mg_ledger wording ID --note TEXT`; otherwise re-gate")
