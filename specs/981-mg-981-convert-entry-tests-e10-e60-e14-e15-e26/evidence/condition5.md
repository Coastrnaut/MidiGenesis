# MG-981 condition 5 (FR: old vs new on the same inputs), prepared 2026-12-08; runs in the post-merge combined gate round (owner 2026-12-08: no build or test run in the slot)

Required matches (equivalence-checklist 1.5): outcome category, estimate sign, p, Holm input, units counted, not_estimable / not_run / technical_failure records; Track B tolerance only where floating-point order differs. Inputs D, S, P only; no registered mode (registered appears only as planted refusals, e.g. test_e41.cpp:449 bounded-registered refused).

| entry | old side | new side | comparison that the gate round runs | record |
|---|---|---|---|---|
| E10 | tests/r6/e10/test_e10.py on the oracle export (old-verdicts.txt: verdict and OK line on the same build) | tests/r6/e10/test_e10.cpp (mg_evidence entry analyze on the recorded runs) | research.r7_equiv_e10 (m6 harness tests/r6/r7/equiv_m6.py --entry E10): old analysis (oracle export) and new `entry analyze` on the same D/S/P inputs, field by field; plus the mutation run (mutation-cases.txt) on the same planted inputs | docs/lab/engineering/rounds/round7/equivalence/e10.md |
| E60 | tests/r6/e60/test_e60.py on the oracle export (old-verdicts.txt: verdict and OK line on the same build) | tests/r6/e60/test_e60.cpp (mg_evidence entry analyze on the recorded runs) | research.r7_equiv_e60: old analysis (oracle export) and new `entry analyze` on the same D/S/P inputs, field by field; plus the mutation run (mutation-cases.txt) on the same planted inputs | docs/lab/engineering/rounds/round7/equivalence/e60.md |
| E14 | tests/r6/e14/test_e14.py on the oracle export (old-verdicts.txt: verdict and OK line on the same build) | tests/r6/e14/test_e14.cpp (mg_evidence entry analyze on the recorded runs) | research.r7_equiv_e14: old analysis (oracle export) and new `entry analyze` on the same D/S/P inputs, field by field; plus the mutation run (mutation-cases.txt) on the same planted inputs | docs/lab/engineering/rounds/round7/equivalence/e14.md |
| E15 | tests/r6/e15/test_e15.py on the oracle export (old-verdicts.txt: verdict and OK line on the same build) | tests/r6/e15/test_e15.cpp (mg_evidence entry analyze on the recorded runs) | research.r7_equiv_e15: old analysis (oracle export) and new `entry analyze` on the same D/S/P inputs, field by field; plus the mutation run (mutation-cases.txt) on the same planted inputs | docs/lab/engineering/rounds/round7/equivalence/e15.md |
| E26 | tests/r6/e26/test_e26.py on the oracle export (old-verdicts.txt: verdict and OK line on the same build) | tests/r6/e26/test_e26.cpp (mg_evidence entry analyze on the recorded runs) | research.r7_equiv_e26: old analysis (oracle export) and new `entry analyze` on the same D/S/P inputs, field by field; plus the mutation run (mutation-cases.txt) on the same planted inputs | docs/lab/engineering/rounds/round7/equivalence/e26.md |

Gate-round step: `ctest --preset windows-msvc-release -R "^research\.r7_equiv_(e10|e60|e14|e15|e26)"` and the feature mutation run; copy the verdict lines here.

## Result (slot-2, feat/mg-981-982-close, main b24c1713e, 2026-12-08 EST; evidence/targeted-tests.txt)
Old (oracle export analysis on the old test's simulated studio and planted inputs) against new (`mg_evidence entry analyze` on the same D/S/P inputs), field by field, plus each harness's failing-verdict guard (one planted difference must fail the comparison):
- research.r7_equiv_e15_failing_verdict ...   Passed    1.65 sec
- research.r7_equiv_e26_failing_verdict ...   Passed    0.69 sec
- research.r7_equiv_e60_failing_verdict ...   Passed   10.44 sec
- research.r7_equiv_e14_failing_verdict ...   Passed   38.81 sec
- research.r7_equiv_e10 ...................   Passed   16.35 sec
- research.r7_equiv_e10_failing_verdict ...   Passed    1.63 sec
- research.r7_equiv_e60 ...................   Passed   17.94 sec
- research.r7_equiv_e26 ...................   Passed    6.74 sec
- research.r7_equiv_e14 ...................   Passed   38.77 sec
- research.r7_equiv_e15 ...................   Passed  969.56 sec
  `r7_equiv_e10: OK (124 checks)`
  `r7_equiv_e60: OK (34 checks)`
  `r7_equiv_e26: OK (51 checks)`
  `r7_equiv_e14: OK (39 checks)`
  `r7_equiv_e15: OK (35 checks)`
Every comparison matched (outcome category, estimate sign, p, Holm input, units counted, not_estimable / not_run / technical_failure records); every failing-verdict guard failed as required (WILL_FAIL). No test invoked `--mode registered` except the planted refusals. The same-input mutation comparison is in evidence/mutation.log.
