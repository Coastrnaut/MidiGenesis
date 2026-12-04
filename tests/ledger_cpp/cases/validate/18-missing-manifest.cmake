# test_round2_audit.py test_04_missing_manifest.
string(JSON doc SET "${doc}" features 143 evidence "[\"${CASE_DIR}/nope.json\"]")
set(EXPECT "MG-144: evidence manifest ${CASE_DIR}/nope.json missing")
