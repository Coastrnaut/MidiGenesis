# test_round2_audit.py test_02_manifest_revision_mismatch: a private manifest copy records another revision. The copy
# starts from the tracked byte copy of MG-144's manifest (owner 2026-12-05: .autonomy/evidence/ is local only).
file(READ "${REPO}/tests/ledger_cpp/fixtures/gate-manifest-MG-137.json" _man)
execute_process(COMMAND git -C "${REPO}" rev-parse "${HEAD}~1" OUTPUT_VARIABLE _prev OUTPUT_STRIP_TRAILING_WHITESPACE)
string(JSON _man SET "${_man}" source_revision "\"${_prev}\"")
file(WRITE "${CASE_DIR}/manifest.json" "${_man}")
string(JSON doc SET "${doc}" features 143 evidence "[\"${CASE_DIR}/manifest.json\"]")
set(EXPECT "source_revision differs from the feature's")
