# Values ledger.py formats with str()/repr(): True and None in a check, a quote in a predecessor id, 0.0 == 0.
string(JSON doc SET "${doc}" features 1 checks 0 exit_code true)
string(JSON doc SET "${doc}" features 1 checks 0 name null)
string(JSON doc SET "${doc}" features 2 checks 0 exit_code 0.0)
string(JSON doc SET "${doc}" features 143 predecessors [=[["MG-14'0"]]=])
set(EXPECT "MG-002: check 'None' exit_code True")
