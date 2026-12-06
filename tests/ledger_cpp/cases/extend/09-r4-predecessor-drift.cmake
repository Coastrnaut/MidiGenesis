# test_ledger_extend.py test_round4_record_predecessor_drift: MG-590's predecessors differ from the plan.
string(JSON doc SET "${doc}" features 589 predecessors [=[["MG-301"]]=])
set(CASE_ARGS validate)
set(EXPECT "MG-590: predecessors")
