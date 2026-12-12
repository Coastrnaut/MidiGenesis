# Contract: command aliases

1. `mg_ledger plan-block <sub> ...` behaves exactly as `mg_ledger round <sub> ...` did.
2. `mg_ledger amend-block6 ...` behaves exactly as `mg_ledger amend-round6 ...` did.
3. `mg_ledger extend --block N ...` behaves exactly as `mg_ledger extend --round N ...` did.
4. Every old spelling still works and prints nothing extra; usage text lists the new spelling and adds "(old name:
   <old>)".
5. Exit codes unchanged: 0 success, 1 refusal, 2 usage error (as today).
