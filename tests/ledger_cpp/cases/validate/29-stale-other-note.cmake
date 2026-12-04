# test_ledger_wording.py: the wording note was made for another gated revision.
include("${CMAKE_CURRENT_LIST_DIR}/_stale.cmake")
string(JSON doc SET "${doc}" features 143 wording_note
    [[{"source_revision": "0123456789abcdef", "blobs": {}, "note": "planted"}]])
set(EXPECT "the wording note was made for gated revision 0123456789, not ")
