# test_ledger_wording.py: the note matches the current blobs, but spec.md did not exist at the gated revision.
include("${CMAKE_CURRENT_LIST_DIR}/_stale.cmake")
execute_process(COMMAND git -C "${REPO}" hash-object -- "${STALE_SPEC}/spec.md" OUTPUT_VARIABLE _bs OUTPUT_STRIP_TRAILING_WHITESPACE)
execute_process(COMMAND git -C "${REPO}" hash-object -- "${STALE_SPEC}/plan.md" OUTPUT_VARIABLE _bp OUTPUT_STRIP_TRAILING_WHITESPACE)
string(JSON doc SET "${doc}" features 326 wording_note
    "{\"source_revision\": \"${STALE_REV}\", \"blobs\": {\"spec.md\": \"${_bs}\", \"plan.md\": \"${_bp}\"}}")
set(EXPECT "spec.md is missing at gated revision")
