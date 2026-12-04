# test_round2_audit.py test_01_check_not_in_manifest: MG-144's check names an invented run.
string(JSON doc SET "${doc}" features 143 checks 0 run_id [["invented-run"]])
set(EXPECT "MG-144: check 'configure' run invented-run not found in any recorded manifest (fabricated pass)")
