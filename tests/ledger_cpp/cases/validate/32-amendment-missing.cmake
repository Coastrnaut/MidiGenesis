# The last record (declared by round6_amendments) is missing: no longer "planned, not appended".
string(JSON _n LENGTH "${doc}" features)
math(EXPR _i "${_n} - 1")
string(JSON doc REMOVE "${doc}" features ${_i})
set(EXPECT "feature IDs must be exactly MG-001..")
