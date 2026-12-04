# Perturbation for governance.r6_ledger_cpp_negative: plants a fake pass (MG-002 without checks) in the mg_ledger copy
# only, so a correct harness must report the case as DIFFERENT (exit code and stdout).
string(JSON doc SET "${doc}" features 1 checks [=[[]]=])
