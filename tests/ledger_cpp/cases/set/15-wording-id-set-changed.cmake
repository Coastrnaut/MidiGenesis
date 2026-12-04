# US2-7 (test_ledger_wording.py test_id_set_change_is_refused): MG-327 gated at 3498bc27; FR-013/FR-014 added later.
string(JSON doc SET "${doc}" features 326 source_revision [["3498bc278fa7305da91389a9de8bdf825275d434"]])
set(CASE_ARGS wording MG-327 --note "x")
set(EXPECT "REFUSED MG-327: FR/SC id set changed (added FR-013, FR-014")
set(EXPECT_UNCHANGED ON)
