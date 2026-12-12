# Quickstart: MG-1003

Build `mg_ledger` and `mg_repo_check` through the build token, then:

1. `mg_ledger spec-history map --out <tmp>/cit.json` on the slot: expect a mapped count and a non-zero "without
   history" count only for features whose folders never existed.
2. `mg_ledger spec-history verify --citations <tmp>/cit.json`: expect `spec history: OK (...)`.
3. `mg_ledger spec-history show --citations <tmp>/cit.json MG-1000 spec.md`: bytes equal `git show <commit>:<path>/spec.md`.
4. `mg_ledger spec-history audit`: lists SPEC_NO_HISTORY features with remedial lines.
5. `ctest -R "^governance\.r8_spec_(history|readers)"` through the test token: all pass.
