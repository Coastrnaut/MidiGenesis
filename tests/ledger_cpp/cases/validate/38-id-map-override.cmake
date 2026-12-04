# MG_ID_MAP_PATH: an id map copy without its amendments header (the ledger's round6_amendments still declare them).
file(READ "${REPO}/docs/lab/engineering/rounds/round6/id-map.json" _map)
string(JSON _map REMOVE "${_map}" amendments)
file(WRITE "${CASE_DIR}/id-map.json" "${_map}")
set(CASE_ENV "MG_ID_MAP_PATH=${CASE_DIR}/id-map.json")
set(EXPECT "ledger valid")
set(EXPECT_EXIT 0)
