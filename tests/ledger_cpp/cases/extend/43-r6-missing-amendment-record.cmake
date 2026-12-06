# test_ledger_extend_round6.py test_missing_amendment_record_after_declaration_rejected: MG-835 removed while
# rp178 stays declared.
string(JSON doc REMOVE "${doc}" features 834)
set(CASE_ARGS validate)
set(EXPECT "ERROR ")
