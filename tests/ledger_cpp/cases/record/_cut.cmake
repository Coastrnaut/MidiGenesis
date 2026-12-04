# Shared setup of cases 17-20 (not a case): the real ledger cut to the 643 records before Round 6, without the
# `round6` block and the Round 6 amendments, `current` inside the cut (the shape `extend --round 6` started from).
string(JSON _n LENGTH "${doc}" features)
while(_n GREATER 643)
    math(EXPR _n "${_n} - 1")
    string(JSON doc REMOVE "${doc}" features ${_n})
endwhile()
string(JSON doc REMOVE "${doc}" round6)
string(JSON doc REMOVE "${doc}" round6_amendments)
string(JSON doc SET "${doc}" current [["MG-643"]])
