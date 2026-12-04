# test_ledger.py test_rejects_mock_only_pass: MG-002's only check is of kind mock.
string(JSON _c GET "${doc}" features 1 checks 0)
string(JSON _c SET "${_c}" kind [["mock"]])
string(JSON doc SET "${doc}" features 1 checks "[${_c}]")
set(EXPECT "MG-002: pass without native-windows evidence (mock-only cannot pass)")
