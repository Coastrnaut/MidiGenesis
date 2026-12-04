# Blocked and failed features with and without blockers; a blocker with pipes and a tab (cell() collapses whitespace).
string(JSON doc SET "${doc}" features 700 state [=["blocked"]=])
string(JSON doc SET "${doc}" features 700 blocker [=["needs | owner\tdecision  now"]=])
string(JSON doc SET "${doc}" features 701 state [=["failed"]=])
string(JSON doc SET "${doc}" features 701 blocker [=[""]=])
string(JSON doc SET "${doc}" features 702 state [=["blocked"]=])
string(JSON doc REMOVE "${doc}" features 702 blocker)
