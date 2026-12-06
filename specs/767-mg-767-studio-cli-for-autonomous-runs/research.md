# Research (MG-767)

- Decision: arms as flags of one command (E29 calls only the studio CLI). Alternative: separate commands per arm
  (rejected: more surface, same code path).
- Decision: verdicts in result.outcome with exit 0 (R6-061 rule; codes 3/4/5 keep io/parse/validation meanings).
- Decision: store curve and fault counts in a `run_end` decision record so inspection reads only the log (C20-R4
  audit trail), not a second store.
- Decision: offline-probe (MG-857) for the out-of-process connection poll; no new OS code.
