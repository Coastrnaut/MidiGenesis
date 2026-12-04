# test_round2_audit.py test_10_unknown_predecessor.
string(JSON doc SET "${doc}" features 143 predecessors [=[["MG-999"]]=])
set(EXPECT "MG-144: predecessor MG-999 unknown")
