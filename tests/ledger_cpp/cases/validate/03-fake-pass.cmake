# test_ledger.py test_rejects_fake_pass_without_checks: MG-002 pass without checks.
string(JSON doc SET "${doc}" features 1 checks [=[[]]=])
set(EXPECT "MG-002: pass without checks (fake pass)")
