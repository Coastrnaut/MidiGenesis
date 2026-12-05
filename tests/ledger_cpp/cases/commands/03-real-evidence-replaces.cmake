# test_ledger.py test_real_updated_evidence_replaces_same_path_entry: re-recording an updated evidence file keeps one
# entry per path whose digest matches the file (MG-063 has a real-validation sub-gate).
include("${CMAKE_CURRENT_LIST_DIR}/../_mg870.cmake")
string(REPLACE "${REPO}/" "" _rel "${MG870_EVIDENCE}")
string(JSON doc SET "${doc}" features 62 real_validation evidence
    "[{\"kind\": \"real-model\", \"path\": \"${_rel}\", \"sha256\": \"0000000000000000000000000000000000000000000000000000000000000000\"}]")
set(CASE_ARGS real MG-063 pending --kind real-model --evidence "${MG870_EVIDENCE}")
set(EXPECT_EXIT 0)
set(CASE_WRITES ON)
