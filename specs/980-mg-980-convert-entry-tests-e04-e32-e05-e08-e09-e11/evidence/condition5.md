# MG-980 condition 5 (FR: old vs new on the same inputs), prepared 2026-12-08, run 2026-12-08 on the merged branch (results at the end)

Required matches (equivalence-checklist 1.5): outcome category, estimate sign, p, Holm input, units counted, not_estimable / not_run / technical_failure records; Track B tolerance only where floating-point order differs. Inputs D, S, P only; no registered mode (registered appears only as planted refusals, e.g. test_e41.cpp:449 bounded-registered refused).

| entry | old side | new side | comparison that the gate round runs | record |
|---|---|---|---|---|
| E04 | tests/r6/e04/test_e04.py on the oracle export (old-verdicts.txt: verdict and OK line on the same build) | tests/r6/e04/test_e04.cpp (mg_evidence entry analyze on the recorded runs) | research.r7_equiv_e04: old analysis (oracle export) and new `entry analyze` on the same D/S/P inputs, field by field; plus the mutation run (mutation-cases.txt) on the same planted inputs | docs/lab/engineering/rounds/round7/equivalence/e04.md |
| E32 | tests/r6/e32/test_e32.py on the oracle export (old-verdicts.txt: verdict and OK line on the same build) | tests/r6/e32/test_e32.cpp (mg_evidence entry analyze on the recorded runs) | research.r7_equiv_e32: old analysis (oracle export) and new `entry analyze` on the same D/S/P inputs, field by field; plus the mutation run (mutation-cases.txt) on the same planted inputs | docs/lab/engineering/rounds/round7/equivalence/e32.md |
| E05 | tests/r6/e05/test_e05.py on the oracle export (old-verdicts.txt: verdict and OK line on the same build) | tests/r6/e05/test_e05.cpp (mg_evidence entry analyze on the recorded runs) | research.r7_equiv_e05: old analysis (oracle export) and new `entry analyze` on the same D/S/P inputs, field by field; plus the mutation run (mutation-cases.txt) on the same planted inputs | docs/lab/engineering/rounds/round7/equivalence/e05.md |
| E08 | tests/r6/e08/test_e08.py on the oracle export (old-verdicts.txt: verdict and OK line on the same build) | tests/r6/e08/test_e08.cpp (mg_evidence entry analyze on the recorded runs) | research.r7_equiv_e08 (m6 harness tests/r6/r7/equiv_m6.py --entry E08): old analysis (oracle export) and new `entry analyze` on the same D/S/P inputs, field by field; plus the mutation run (mutation-cases.txt) on the same planted inputs | docs/lab/engineering/rounds/round7/equivalence/e08.md |
| E09 | tests/r6/e09/test_e09.py on the oracle export (old-verdicts.txt: verdict and OK line on the same build) | tests/r6/e09/test_e09.cpp (mg_evidence entry analyze on the recorded runs) | research.r7_equiv_e09 (m6 harness tests/r6/r7/equiv_m6.py --entry E09): old analysis (oracle export) and new `entry analyze` on the same D/S/P inputs, field by field; plus the mutation run (mutation-cases.txt) on the same planted inputs | docs/lab/engineering/rounds/round7/equivalence/e09.md |
| E11 | tests/r6/e11/test_e11.py on the oracle export (old-verdicts.txt: verdict and OK line on the same build) | tests/r6/e11/test_e11.cpp (mg_evidence entry analyze on the recorded runs) | research.r7_equiv_e11 (m6 harness tests/r6/r7/equiv_m6.py --entry E11): old analysis (oracle export) and new `entry analyze` on the same D/S/P inputs, field by field; plus the mutation run (mutation-cases.txt) on the same planted inputs | docs/lab/engineering/rounds/round7/equivalence/e11.md |

Gate-round step: `ctest --preset windows-msvc-release -R "^research\.r7_equiv_(e04|e32|e05|e08|e09|e11)"` and the feature mutation run; copy the verdict lines here.

## Results (2026-12-08/09, slot-5 branch feat/mg-979-980-close, main 227f74615 merged, through the test token)

Each research.r7_equiv_eNN compares the old analysis (oracle export) with the new `entry analyze` on the same D/S/P inputs, field by field (outcome category, estimate sign, p, Holm input, units, not_estimable / not_run / technical_failure records); it prints OK only when every field matches, and its _failing_verdict twin (one planted differing field) must fail. All passed:

    Test #1592: research.r7_equiv_e04 .............................   Passed  201.35 sec
    Test #1571: research.r7_equiv_e05 .............................   Passed   36.92 sec
    Test #1572: research.r7_equiv_e05_failing_verdict .............   Passed    2.47 sec
    Test #1573: research.r7_equiv_e08 .............................   Passed  317.59 sec
    Test #1574: research.r7_equiv_e08_failing_verdict .............   Passed    1.92 sec
    Test #1575: research.r7_equiv_e09 .............................   Passed   12.14 sec
    Test #1576: research.r7_equiv_e09_failing_verdict .............   Passed    0.60 sec
    Test #1577: research.r7_equiv_e11 .............................   Passed   12.78 sec
    Test #1578: research.r7_equiv_e11_failing_verdict .............   Passed    0.36 sec
    Test #1588: research.r7_equiv_e32 .............................   Passed  262.74 sec

Old side alone: evidence/old-verdicts.txt (6 of 6 exit 0 with their OK lines). Same planted inputs on both sides: evidence/mutation.log, `mutation run: OK entries=6 cases=73`, every case old = new. No Track B tolerance was needed beyond what the harnesses already allow for floating-point order.
