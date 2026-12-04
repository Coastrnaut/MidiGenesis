# test_round2_audit.py test_03_dirty_manifest: a private manifest copy recorded a dirty worktree.
string(JSON _m GET "${doc}" features 143 evidence 0)
file(READ "${REPO}/${_m}" _man)
string(JSON _man SET "${_man}" worktree_dirty true)
file(WRITE "${CASE_DIR}/manifest.json" "${_man}")
string(JSON doc SET "${doc}" features 143 evidence "[\"${CASE_DIR}/manifest.json\"]")
set(EXPECT "recorded a dirty worktree")
