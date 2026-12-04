# Round-1 history changes the baseline report shows: a blocked record with a multi-line blocker and no next action,
# an open real-validation sub-gate with pipes.
string(JSON doc SET "${doc}" features 10 state [=["blocked"]=])
string(JSON doc SET "${doc}" features 10 blocker [=["a|b\nc"]=])
string(JSON doc SET "${doc}" features 10 next_action null)
string(JSON doc SET "${doc}" features 69 real_validation [=[{"state": "pending", "scope": "x|y", "note": "line\nbreak"}]=])
