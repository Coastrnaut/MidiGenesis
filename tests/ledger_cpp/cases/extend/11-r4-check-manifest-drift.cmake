# test_ledger_extend.py test_manifest_record_drift: a manifest copy whose MG-582 name differs from the plan.
file(READ "${REPO}/docs/lab/engineering/rounds/round4/ledger-append.json" _m)
string(JSON _m SET "${_m}" features 0 name [["planted name"]])
file(WRITE "${CASE_DIR}/bad-manifest.json" "${_m}")
set(CASE_ARGS extend --round 4 --check-manifest --manifest "${CASE_DIR}/bad-manifest.json")
set(EXPECT "STALE")
set(EXPECT_UNCHANGED ON)
