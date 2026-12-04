# test_ledger_wording.py: the note pins other blob hashes (spec.md edited after the note).
include("${CMAKE_CURRENT_LIST_DIR}/_stale.cmake")
string(JSON doc SET "${doc}" features 143 wording_note
    "{\"source_revision\": \"${STALE_REV}\", \"blobs\": {\"spec.md\": \"x\", \"plan.md\": \"y\"}, \"note\": \"planted\"}")
set(EXPECT "spec.md was edited after the wording note; a further edit needs a new note")
