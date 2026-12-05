# test_round2_audit.py test_03_dirty_manifest: a private manifest copy recorded a dirty worktree. The copy starts from
# the tracked byte copy of MG-144's manifest (owner 2026-12-05: .autonomy/evidence/ is local only).
file(READ "${REPO}/tests/ledger_cpp/fixtures/gate-manifest-MG-137.json" _man)
string(JSON _man SET "${_man}" worktree_dirty true)
file(WRITE "${CASE_DIR}/manifest.json" "${_man}")
string(JSON doc SET "${doc}" features 143 evidence "[\"${CASE_DIR}/manifest.json\"]")
set(EXPECT "recorded a dirty worktree")
