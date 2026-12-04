# test_ledger.py test_round3_dependency_and_new_pending_ids: MG-302's predecessors differ from the plan.
string(JSON doc SET "${doc}" features 301 predecessors [=[["MG-300"]]=])
set(EXPECT "MG-302: predecessors ['MG-300'] differ from plan ['MG-301']")
