# test_ledger.py test_rejects_real_validation_pass_with_mock: MG-063's real validation passes on mock evidence.
string(JSON doc SET "${doc}" features 62 real_validation state [["pass"]])
string(JSON doc SET "${doc}" features 62 real_validation evidence [=[[{"kind": "mock"}]]=])
set(EXPECT "MG-063: real_validation pass requires real (non-mock, non-build) evidence")
