# A manifest that is not JSON.
file(WRITE "${CASE_DIR}/broken.json" "{not json")
string(JSON doc SET "${doc}" features 143 evidence "[\"${CASE_DIR}/broken.json\"]")
set(EXPECT "MG-144: evidence manifest ${CASE_DIR}/broken.json unreadable")
