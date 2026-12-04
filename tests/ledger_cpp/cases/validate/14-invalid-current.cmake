# The current feature is not a ledger record.
string(JSON doc SET "${doc}" current [["MG-999"]])
set(EXPECT "current feature invalid")
