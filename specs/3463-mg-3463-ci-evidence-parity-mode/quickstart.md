# Quickstart: MG-3463

1. `git grep -n "PARITY" -- tests/ledger_cpp` finds nothing.
2. `git diff` of the script shows removed lines and the shorter head only.
3. In the full test run: `governance.ci_evidence` passes with `ci_evidence.cmake: all cases ok`.

## Evidence of the deferred run (T005)

2026-12-18, Windows Release, slot-7 (branch feat/mg-3434-3465-tooling from main 6e8dba723; the code landed on main earlier):

governance.ci_evidence was retired with the historical checks by Phase 2 D3 (cf1b87619f, owner-approved slim-down), so it is no longer a CTest. The same driver was run directly with the arguments of its last registration (dd7b02569e): `cmake -DMG_LEDGER=<mg_ledger> -DREPO=<slot> -DSCRATCH=<build>/ledger_cpp/ci_evidence -P tests/ledger_cpp/ci_evidence.cmake` -> `ci_evidence.cmake: all cases ok`, exit 0 (the planned planted failure is announced and reached the end). `git grep DPARITY -- tests/ledger_cpp` finds nothing. Log: MidiGenesis-tmp/f-programme/slot7-direct17.log.
