# Research: MG-835

- **R1 Exit-code check**: CTest `WILL_FAIL` only inverts pass/fail, and a PASS_REGULAR_EXPRESSION makes CTest ignore the
  exit code (CTest docs, test properties). Decision: a `cmake -P` wrapper with execute_process RESULT_VARIABLE checks
  the exact code and the output pattern. Alternative (Python expect_exit.py) rejected by the owner tooling rule.
- **R2 Observed codes (2026-12-06)**: no arguments 2 (usage on stdout); unknown preset 5; analyze missing file 3; unknown
  strategy id 5; unknown role 5; malformed strategy 5; campaign resume missing 3; midi-export no arguments 2 (usage);
  midi-export missing file 4 (reference says 3 for a missing file: reported).
- **R3 Honesty source**: `ctest --show-only=json-v1` lists every configured test with its command and properties; 723
  pass-pattern tests today (the audit counted 557 settings in sources on 2026-12-02). Decision: reasons grouped by
  program and by name pattern so each test has exactly one explicit reason; reviewed in one file.
- **R4 Planted defects**: product sources are out of bounds (P2), so plants are harness-level: an environment switch
  or script option withholds the step or substitutes the observed value; the test must then fail.
- **R5 F8-01 status**: still open on this build (compose on an empty folder leaves two files); not tested as fixed.
