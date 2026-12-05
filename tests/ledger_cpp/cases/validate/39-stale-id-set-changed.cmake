# test_ledger_wording.py: matching wording note, but the FR/SC id set of spec.md changed since the gated revision
# (MG-327 gated at the commit that added its spec.md, 3498bc27; FR-013 and FR-014 were added later).
set(_rev 249f5afccb066559003efc61632df6d93feb3cd1)
string(JSON _sp GET "${doc}" features 326 spec_path)
execute_process(COMMAND git -C "${REPO}" hash-object -- "${_sp}/spec.md" OUTPUT_VARIABLE _bs OUTPUT_STRIP_TRAILING_WHITESPACE)
execute_process(COMMAND git -C "${REPO}" hash-object -- "${_sp}/plan.md" OUTPUT_VARIABLE _bp OUTPUT_STRIP_TRAILING_WHITESPACE)
string(JSON doc SET "${doc}" features 326 source_revision "\"${_rev}\"")
string(JSON doc SET "${doc}" features 326 wording_note
    "{\"source_revision\": \"${_rev}\", \"blobs\": {\"spec.md\": \"${_bs}\", \"plan.md\": \"${_bp}\"}}")
set(EXPECT "FR/SC id set changed (added FR-013, FR-014")
