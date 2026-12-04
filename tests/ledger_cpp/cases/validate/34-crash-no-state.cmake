# ledger.py stops with KeyError: a record without "state". Both print nothing on stdout and exit 1.
string(JSON doc REMOVE "${doc}" features 5 state)
set(EXPECT_EMPTY_STDOUT ON)
