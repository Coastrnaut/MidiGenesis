# test_round2_audit.py test_12_predecessor_differs_from_plan.
string(JSON doc SET "${doc}" features 143 predecessors [=[["MG-140"]]=])
set(EXPECT "MG-144: predecessors ['MG-140'] differ from plan ['MG-143']")
