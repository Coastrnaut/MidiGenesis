# Quickstart: MG-1097

1. `ctest --preset agent-ninja-release -R "^governance\.r8_qualification$"` (through the test token): expected
   `qualification_fixture: OK`; every planted set gives its expected status.
2. On a candidate (WIN): bind the six technical rows from the targeted-run logs and the MG-1096 record; give the owner
   the three templates; bind the owner files; run `-DMODE=summary`.
3. Read `.autonomy/evidence/MG-1097/<sha>/summary.txt`: missing owner or host rows appear under "missing", never under
   "qualified"; the decision line from the evaluation stays HOLD.
