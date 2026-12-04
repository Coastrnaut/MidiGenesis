# test_ledger.py test_rejects_missing_ids / test_round2_audit.py test_removed_id: a record before the last is removed.
string(JSON _n LENGTH "${doc}" features)
math(EXPR _i "${_n} - 2")
string(JSON doc REMOVE "${doc}" features ${_i})
set(EXPECT "feature IDs must be exactly MG-001..")
